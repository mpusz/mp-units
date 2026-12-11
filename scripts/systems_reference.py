#!/usr/bin/env python3
"""
Generate reference documentation for mp-units systems from C++ header files.

This script parses system header files and generates markdown documentation including:
- Dimensions index (alphabetical list)
- Quantities index (alphabetical list)
- Units index (alphabetical list)
- Per-system reference pages with base/derived units separated
"""

import hashlib
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path
from typing import Dict, List, Optional, Set


@dataclass
class Dimension:
    """Represents a dimension definition"""

    name: str
    symbol: str
    namespace: str
    file: str


@dataclass
class Quantity:
    """Represents a quantity specification"""

    name: str
    parent: Optional[str] = None
    dimension: Optional[str] = None
    equation: Optional[str] = None
    namespace: str = ""
    file: str = ""
    is_kind: bool = False
    non_negative: bool = False
    # the quantity this one declares opposite with `opposite_of` (e.g. "isq::altitude"), from C++
    declared_opposite: str = ""
    alias_target: Optional[str] = (
        None  # If this is an alias, the name of the original quantity
    )
    # Fields from C++ extraction
    dimensional_formula: Optional[str] = (
        None  # Calculated dimensional formula (e.g., "L²MT⁻³")
    )
    character: str = (
        "scalar"  # Quantity character label: scalar, complex scalar, vector, tensor, complex vector, complex tensor
    )
    kind_of: str = ""  # e.g., "isq::length" - from C++ get_kind()
    parent_from_cpp: str = ""  # e.g., "isq::length" or "<root>" - from C++ qs._parent_
    hierarchy_root: str = ""  # e.g., "isq::length" - from C++ get_hierarchy_root()
    secondary_namespaces: list = (
        None  # Namespaces where accessible via using declarations
    )
    per_condition: bool = (
        False  # Defined per photometric condition (MP_UNITS_PHOTOMETRIC_QSPEC)
    )


@dataclass
class Unit:
    """Represents a unit definition"""

    name: str
    symbol: str
    unit_symbols: list = None  # List of unit_symbol names (e.g., ['Ω', 'ohm'])
    # Prefixed unit_symbol entries, as (exponent, prefix, symbol, essential).
    # Coverage is deliberately not uniform - most units carry symbols for only
    # some prefixes - so listing them is the only way a reader can tell which
    # combinations exist.
    prefixed_symbols: list = None
    definition: str = ""
    namespace: str = ""  # Full namespace path (e.g., "mp_units::usc::survey1893")
    file: str = ""
    is_alias: bool = False
    is_base: bool = False  # True if kind_of<> with no equation
    subnamespace: Optional[str] = None  # Relative subnamespace (e.g., "survey1893")
    origin_namespace: Optional[str] = (
        None  # Original namespace where defined (e.g., "non_si")
    )
    secondary_namespaces: list = (
        None  # Namespaces where accessible via using declarations
    )
    alias_target: Optional[str] = (
        None  # If this is an alias, the name of the original entity
    )

    def __post_init__(self):
        if self.unit_symbols is None:
            self.unit_symbols = []
        if self.prefixed_symbols is None:
            self.prefixed_symbols = []


@dataclass
class PointOrigin:
    """Represents a point origin definition"""

    name: str
    origin_type: str  # 'absolute' or 'relative'
    definition: str = (
        ""  # Template parameter (e.g., "isq::thermodynamic_temperature" or "point<...>")
    )
    namespace: str = ""
    file: str = ""
    alias_target: Optional[str] = (
        None  # If this is an alias, the name of the original entity
    )
    secondary_namespaces: list = (
        None  # Namespaces where accessible via using declarations
    )


@dataclass
class Prefix:
    """Represents a prefix definition (like 'kilo' or 'mega')"""

    name: str
    symbol: str
    definition: str = (
        ""  # Magnitude/scale (e.g., "mag_power<10, 3>" or "mag_power<2, 10>")
    )
    namespace: str = ""
    secondary_namespaces: list = (
        None  # Namespaces where accessible via using declarations
    )
    file: str = ""


ACRONYM_SYSTEMS = frozenset(
    {"cgs", "codata", "hep", "iau", "iec", "iec80000", "isq", "iupac", "si", "usc"}
)


def system_display_name(namespace: str) -> str:
    """Human-readable name for a system namespace.

    Single definition on purpose: this list used to be duplicated in three places, so adding
    a system meant fixing it three times and the first two fixes looked complete.
    """
    if namespace == "isq_angle":
        return "ISQ Angle"
    if namespace in ACRONYM_SYSTEMS:
        return namespace.upper()
    return namespace.replace("_", " ").title()


@dataclass
class Constant:
    """Represents a physical constant definition (like 'speed_of_light_in_vacuum' or 'planck_constant')"""

    name: str
    symbol: str
    unit_symbols: list = None  # List of unit_symbol names (e.g., ['π', 'h'])
    definition: str = ""  # Value expression (e.g., "mag<299'792'458> * metre / second")
    # Relative standard uncertainty magnitude for a measured constant (e.g.,
    # "mag_ratio<22, 10> * mag_power<10, -5>"); empty for constants that are exact by definition
    relative_standard_uncertainty: str = ""
    # Absolute standard uncertainty expression for a measured constant declared with the
    # `uncertainty` wrapper (e.g., "mag_ratio<15, 10> * mag_power<10, -15> * m3 / kg /
    # s2"); empty when the constant is exact or declares the relative form instead
    standard_uncertainty: str = ""
    namespace: str = ""
    file: str = ""
    subnamespace: Optional[str] = None  # Relative subnamespace (e.g., "codata2022")
    alias_target: Optional[str] = (
        None  # If this is an alias, the name of the original entity
    )
    secondary_namespaces: list = (
        None  # Namespaces where accessible via using declarations
    )

    def __post_init__(self):
        if self.unit_symbols is None:
            self.unit_symbols = []


CORE_UNITS_SECTION_START = "// common dimensionless units"
# The section ends where its `// clang-format off` block does. A prose comment
# after it made a poor marker: a doc-comment pass rewrote it and the section,
# with `percent`, `ppm`, and `pi`, vanished from the reference.
CORE_UNITS_SECTION_END = "// clang-format on"


def core_units_section(content: str) -> Optional[str]:
    """Return the text between the core units markers, or None if there is none."""
    start = content.find(CORE_UNITS_SECTION_START)
    if start == -1:
        return None
    end = content.find(CORE_UNITS_SECTION_END, start)
    if end == -1:
        return None
    return content[start:end]


def find_core_units_header(source_root: Path) -> Optional[Path]:
    """Locate the framework header defining the core dimensionless units.

    Which framework component holds these definitions is an implementation detail that has
    changed before, so the section markers are searched for instead of a file name being
    hardcoded — a missing section would silently drop `percent`, `ppm`, and `pi` from the
    generated reference.
    """
    framework_dir = source_root / "src/core/include/mp-units/framework"
    for path in sorted(framework_dir.glob("*.h")):
        if core_units_section(path.read_text()) is not None:
            return path
    return None


@dataclass
class SystemInfo:
    """Information about a system (namespace-based)"""

    namespace: str
    files: List[Path] = field(default_factory=list)
    dimensions: List[Dimension] = field(default_factory=list)
    quantities: List[Quantity] = field(default_factory=list)
    units: List[Unit] = field(default_factory=list)
    point_origins: List[PointOrigin] = field(default_factory=list)
    prefixes: List[Prefix] = field(default_factory=list)
    constants: List[Constant] = field(default_factory=list)
    inline_subnamespaces: Set[str] = field(
        default_factory=set
    )  # Track inline subnamespaces (e.g., "si2019", "codata2018")
    imported_systems: Set[str] = field(
        default_factory=set
    )  # Track systems imported via using declarations (e.g., {"si"})
    # The `non_si` units that `si` re-exports with using-declarations
    si_reexports: Set[str] = field(default_factory=set)
    # SI splits its unit symbols across a cheap header and a complete one; both
    # are recorded so the reference can say which include a symbol needs.
    essential_symbols_header: Optional[str] = None
    full_symbols_header: Optional[str] = None


class SystemsParser:
    """Parser for mp-units system header files"""

    def __init__(self, systems_dir: Path):
        self.systems_dir = systems_dir
        self.systems: Dict[str, SystemInfo] = {}
        self.parsed_files: Set[Path] = set()  # Track parsed files to avoid duplicates
        # Determine the source root directory for parsing core framework files
        # systems_dir is src/systems/include/mp-units/systems, so we need to go up 5 levels to get to repo root
        self.source_root = systems_dir.parent.parent.parent.parent.parent

    @staticmethod
    def _normalize_condition_unit_templates(content: str) -> str:
        """Rewrite per-condition unit templates into the plain named-unit form.

        Units that serve several photometric conditions are defined as a class template plus an
        `_of` variable template, with the plain name aliasing the default instantiation (see
        `si/units.h`). They are documented as the single SI unit they are, so the definitions are
        folded back into `inline constexpr struct NAME : named_unit<...> {} NAME;`, preferring an
        explicit default-condition specialization over the primary template.
        """
        pattern = re.compile(
            r"template<[^>\n]*>\s*\n\s*struct\s+(\w+)_(<[^>\n]*>)?(?:\s+final)?\s*:\s*"
            r"named_unit<(.+?)>\s*\{\}\s*;",
            re.DOTALL,
        )
        primary: dict[str, str] = {}
        default_spec: dict[str, str] = {}
        for match in pattern.finditer(content):
            name, spec_args, definition = match.group(1), match.group(2), match.group(3)
            # a `_of<C>` reference denotes the same entity under another condition; `kind_of`
            # is a framework specifier and must survive
            definition = re.sub(r"\b(?!kind_of\b)(\w+)_of<[^<>]*>", r"\1", definition)
            definition = re.sub(r"(\w+)_<[^>]*>\{\}", r"\1", definition)
            if spec_args:
                default_spec[name] = definition
            else:
                primary[name] = definition
        if not primary and not default_spec:
            return content
        content = pattern.sub("", content)
        # drop the `_of` variable templates and forward declarations they leave behind
        content = re.sub(
            r"template<[^>\n]*>\s*\n\s*constexpr\s+\w+_<[^>\n]*>\s+\w+_of\s*;",
            "",
            content,
        )
        content = re.sub(r"template<[^>\n]*>\s*\n\s*struct\s+\w+_\s*;", "", content)

        def fold(match: re.Match) -> str:
            name = match.group(1)
            definition = default_spec.get(name, primary.get(name))
            if definition is None:
                return match.group(0)
            return f"inline constexpr struct {name} final : named_unit<{definition}> {{}} {name};"

        return re.sub(
            r"inline\s+constexpr\s+auto\s+(\w+)\s*=\s*\1_of<>\s*;", fold, content
        )

    @staticmethod
    def _strip_comments(content: str) -> str:
        """Remove C++ comments and macro definitions from source code"""
        # Remove multi-line comments /* ... */
        content = re.sub(r"/\*.*?\*/", "", content, flags=re.DOTALL)
        # Remove single-line comments //...
        content = re.sub(r"//.*?$", "", content, flags=re.MULTILINE)
        # Remove `#define` directives (including their backslash continuations) so that
        # macro bodies (e.g. MP_UNITS_PHOTOMETRIC_QSPEC) are never parsed as definitions
        content = re.sub(
            r"^[ \t]*#[ \t]*define\b(?:[^\n]*\\\n)*[^\n]*",
            "",
            content,
            flags=re.MULTILINE,
        )
        return content

    def parse_all_systems(self):
        """Parse all system header files, following include order"""
        # First, parse core framework entities
        self._parse_core_framework()

        # Find all main system headers (both top-level and in subdirectories)
        main_headers = []

        # Top-level headers
        for header_file in self.systems_dir.glob("*.h"):
            if not header_file.name.startswith("_"):
                main_headers.append(header_file)

        # Subdirectory main headers (like si/si.h, isq/isq.h)
        for subdir in self.systems_dir.iterdir():
            if subdir.is_dir():
                # Look for main header with same name as directory
                main_header = subdir.parent / f"{subdir.name}.h"
                if main_header.exists() and main_header not in main_headers:
                    main_headers.append(main_header)

        # The order of `glob()` and `iterdir()` is the order of the filesystem, which
        # differs between machines, and the first system to declare a name owns its
        # unqualified references, so an unsorted list made the generated pages differ too.
        main_headers.sort()

        # Parse each main header and its includes
        # The parse_system_with_includes method follows include directives,
        # ensuring dependencies are parsed before dependents (just like C++ compilation)
        for main_header in main_headers:
            self.parse_system_with_includes(main_header)

    def populate_secondary_namespaces(self):
        """Populate secondary_namespaces for entities based on using-declarations"""
        # For now, this is a placeholder. We'll populate this when we parse
        # using-declarations like "using si::unit_symbols::cm;" in CGS
        # This will map cm as a secondary namespace access point to centimetre
        pass

    def _parse_core_framework(self):
        """Parse core framework entities (built-in units and quantities)"""
        # Create a synthetic "core" system (empty namespace = mp_units::)
        core_system = SystemInfo(namespace="")
        self.systems["core"] = core_system

        # Hardcode dimensionless quantity - it's a fundamental identity
        dimensionless_qty = Quantity(
            name="dimensionless",
            parent="",
            dimension="dimensionless",
            equation="",  # No equation for dimensionless
            namespace="mp_units",
            file="quantity_spec.h",
            is_kind=True,
            alias_target="",
            dimensional_formula="1",
            character="scalar",
            kind_of="dimensionless",
            parent_from_cpp="<root>",
            hierarchy_root="dimensionless",  # Root of its own hierarchy
        )
        core_system.quantities.append(dimensionless_qty)

        # Hardcode dimension_one - the identity dimension for dimensionless quantities
        dimension_one_dim = Dimension(
            name="dimension_one",
            symbol="1",
            namespace="mp_units",
            file="dimension.h",
        )
        core_system.dimensions.append(dimension_one_dim)

        # Hardcode 'one' unit - it's a fundamental identity
        one_unit = Unit(
            name="one",
            symbol="1",
            definition="",  # No definition for one
            namespace="mp_units",
            file="unit.h",
            is_base=True,
        )
        core_system.units.append(one_unit)

        # Parse other units from the framework component defining them
        unit_path = find_core_units_header(self.source_root)
        if unit_path is None:
            # an error, not a warning: the reference built without these looks
            # complete, and a warning in the `properdocs serve` log went unnoticed
            raise RuntimeError(
                "no framework header has a section between "
                f"'{CORE_UNITS_SECTION_START}' and '{CORE_UNITS_SECTION_END}'; "
                "without it `percent`, `ppm`, and `pi` would be missing from the reference"
            )
        try:
            # Extract the section by its comment markers, then strip comments
            content = self._strip_comments(core_units_section(unit_path.read_text()))
            # Parse units at mp_units namespace level (no sub-namespace)
            self._parse_units(
                content, core_system, str(unit_path), namespace_to_search=None
            )
            # Parse constants before aliases so aliases can find their targets
            self._parse_constants(content, core_system, str(unit_path))
            self._parse_aliases(content, core_system, str(unit_path))
            # Parse unit_symbols after constants so constants can be matched
            self._parse_unit_symbols(content, core_system, str(unit_path))
        except Exception as e:
            print(f"Warning: Could not parse {unit_path}: {e}")
        # Users include core.h, never the framework component the definitions were read from
        core_header = self.source_root / "src/core/include/mp-units/core.h"
        core_system.files.append(core_header)

    def parse_system_with_includes(self, main_header: Path):
        """Parse a system header and all its includes in order"""
        content = self._strip_comments(main_header.read_text())

        # Extract includes from this header
        include_pattern = r"#include\s+<mp-units/systems/([^>]+)>"
        includes = []

        for match in re.finditer(include_pattern, content):
            include_path = match.group(1)
            # Resolve relative to systems directory (already at mp-units/systems/)
            included_file = self.systems_dir / include_path
            if included_file.exists():
                includes.append(included_file)

        # Parse all included files first (in order)
        for included in includes:
            self.parse_system_with_includes(included)

        # Parse the main file
        self.parse_system_header(main_header)

        # If this is an umbrella header (has includes but didn't establish its own namespace),
        # add it to the system determined by its included files
        if includes:
            # Check if main_header established its own namespace
            namespace_match = re.search(r"namespace\s+mp_units::(\w+)", content)
            if not namespace_match:
                namespace_match = re.search(
                    r"namespace\s+mp_units\s*\{[^}]*namespace\s+(\w+)", content
                )

            # If no namespace found, this is an umbrella header
            if not namespace_match:
                # Find which system the included files belong to
                for included in includes:
                    for system in self.systems.values():
                        if included in system.files and main_header not in system.files:
                            system.files.insert(
                                0, main_header
                            )  # Add as first entry (primary header)
                            break
                    break  # Only need to check first included file

    def parse_system_header(self, header_file: Path):
        """Parse a single system header file"""
        # Skip if already parsed
        if header_file in self.parsed_files:
            return

        self.parsed_files.add(header_file)
        content = self._normalize_condition_unit_templates(
            self._strip_comments(header_file.read_text())
        )

        # Extract namespace
        namespace_match = re.search(r"namespace\s+mp_units::(\w+)", content)
        if not namespace_match:
            namespace_match = re.search(
                r"namespace\s+mp_units\s*\{[^}]*namespace\s+(\w+)", content
            )

        if not namespace_match:
            return

        namespace = namespace_match.group(1)
        # `non_si` is documented on the SI page, as its header lives in `si/`
        units_namespace = "auto"
        reexports = None
        if namespace == "non_si":
            namespace = "si"
            units_namespace = "non_si"
            reexports = re.search(r"namespace\s+si\s*\{([^{}]*)\}", content)
            if reexports:
                si_reexports = set(
                    re.findall(r"using\s+non_si::(\w+)\s*;", reexports.group(1))
                )

        # Get or create system info
        if namespace not in self.systems:
            self.systems[namespace] = SystemInfo(namespace=namespace)

        system = self.systems[namespace]
        if header_file not in system.files:
            system.files.append(header_file)
        if units_namespace == "non_si" and reexports:
            system.si_reexports |= si_reexports

        # Parse content
        self._parse_dimensions(content, system, str(header_file))
        self._parse_quantities(content, system, str(header_file))
        # Detect inline subnamespaces early so other parsers can use this information
        self._detect_inline_subnamespaces(content, system)
        self._parse_constants(
            content, system, str(header_file)
        )  # Parse constants before units so using declarations can find them
        self._parse_units(content, system, str(header_file), units_namespace)
        self._parse_point_origins(content, system, str(header_file))
        self._parse_prefixes(content, system, str(header_file))
        self._parse_aliases(content, system, str(header_file))
        self._parse_using_declarations(content, system, str(header_file))
        self._parse_using_namespace_directives(content, system, str(header_file))
        # Parse unit_symbols after inline namespace detection so it can match correctly
        self._parse_unit_symbols(content, system, str(header_file))

    def _detect_inline_subnamespaces(self, content: str, system: SystemInfo):
        """Detect and store inline subnamespaces"""
        # Pattern: inline namespace NAME {
        inline_ns_pattern = r"inline\s+namespace\s+(\w+)\s*\{"
        for match in re.finditer(inline_ns_pattern, content):
            subns_name = match.group(1)
            if subns_name not in ["unit_symbols"]:  # Skip unit_symbols
                system.inline_subnamespaces.add(subns_name)

    def _is_in_namespace(self, content: str, pos: int, namespace: str) -> bool:
        """Check if position is inside the specified namespace (not in a nested namespace)"""
        if not namespace:
            return True  # No namespace filtering

        before_pos = content[:pos]

        # Find the last namespace declaration before this position
        # Handle both "namespace astronomy {" and "namespace mp_units::astronomy {"
        namespace_pattern = rf"namespace\s+(?:mp_units::)?{re.escape(namespace)}\s*{{"
        last_match = None
        for match in re.finditer(namespace_pattern, before_pos):
            last_match = match

        if not last_match:
            return False  # Not in the namespace at all

        # Check if we're still inside that namespace (not closed yet)
        section_after = before_pos[last_match.end() :]
        open_braces = (
            section_after.count("{") + 1
        )  # +1 for the opening brace of namespace
        close_braces = section_after.count("}")

        return open_braces > close_braces

    def _detect_origin_namespace(
        self, content: str, match_pos: int, system_namespace: str
    ) -> Optional[str]:
        """Detect the origin namespace path (e.g., 'mp_units::non_si' or 'mp_units::si::si2019')"""
        before_match = content[:match_pos]

        # Track ALL namespaces
        namespace_stack = []
        brace_depth = 0

        i = 0
        while i < len(before_match):
            char = before_match[i]

            if char == "{":
                brace_depth += 1
            elif char == "}":
                brace_depth -= 1
                while namespace_stack and brace_depth < namespace_stack[-1][1]:
                    namespace_stack.pop()

            if before_match[i : i + 6] == "inline":
                # Check if this is "inline namespace"
                rest = before_match[i + 6 :]
                inline_ns_match = re.match(r"\s+namespace\s+(\S+)\s*\{", rest)
                if inline_ns_match:
                    ns_name = inline_ns_match.group(1)
                    # Track inline namespaces except unit_symbols
                    if ns_name not in ["unit_symbols"]:
                        # The namespace will be at the NEXT brace depth (after its opening brace)
                        target_depth = brace_depth + 1
                        # Handle qualified names like "mp_units::si" - add each part
                        if "::" in ns_name:
                            for part in ns_name.split("::"):
                                namespace_stack.append((part, target_depth))
                        else:
                            namespace_stack.append((ns_name, target_depth))
                    # Skip past "inline namespace name {" and manually increment brace depth
                    i += (
                        6 + len(inline_ns_match.group(0)) - 1
                    )  # -1 because we want to land on the {
                    brace_depth += 1  # Account for the opening brace
                    i += 1  # Move past the {
                    continue
            elif before_match[i : i + 9] == "namespace":
                rest = before_match[i + 9 :]
                # Match "namespace name {" - name can contain ::
                ns_match = re.match(r"\s+(\S+)\s*\{", rest)
                if ns_match:
                    ns_name = ns_match.group(1)
                    # Track all namespaces except unit_symbols
                    if ns_name not in ["unit_symbols"]:
                        # The namespace will be at the NEXT brace depth (after its opening brace)
                        target_depth = brace_depth + 1
                        # Handle qualified names like "mp_units::si" - add each part
                        if "::" in ns_name:
                            for part in ns_name.split("::"):
                                namespace_stack.append((part, target_depth))
                        else:
                            namespace_stack.append((ns_name, target_depth))
                    # Skip past "namespace name {" and manually increment brace depth
                    i += (
                        9 + len(ns_match.group(0)) - 1
                    )  # -1 because we want to land on the {
                    brace_depth += 1  # Account for the opening brace
                    i += 1  # Move past the {
                    continue

            i += 1

        # Build the full namespace path
        if namespace_stack:
            ns_names = [ns[0] for ns in namespace_stack]

            # If we have more than one namespace level (system + subnamespace(s)), return full path
            # E.g., ["si", "si2019"] or ["usc", "survey1893"]
            if len(ns_names) > 1:
                return "::".join(ns_names)
            # Also return if we have special standalone namespaces like "non_si"
            elif ns_names and ns_names[0] in ["non_si"]:
                return "::".join(ns_names)

        return None

    def _get_nested_namespace(
        self,
        content: str,
        match_pos: int,
        system_namespace: str,
        include_inline: bool = False,
    ) -> Optional[str]:
        """Detect if a match is inside a nested namespace and return the nested namespace name

        Args:
            content: The content to search
            match_pos: Position of the match
            system_namespace: The system namespace
            include_inline: If True, also return inline namespaces. If False, skip them.
        """
        before_match = content[:match_pos]

        # Namespaces that should NOT be treated as subnamespaces for display purposes
        excluded_namespaces = {
            "mp_units",
            "unit_symbols",
            "non_si",
            system_namespace,
        }

        # Track all namespace openings with their brace depth
        namespace_stack = []
        brace_depth = 0

        # Process character by character to accurately track braces
        i = 0
        while i < len(before_match):
            char = before_match[i]

            if char == "{":
                brace_depth += 1
            elif char == "}":
                brace_depth -= 1
                # Pop namespace when scope closes
                while namespace_stack and brace_depth <= namespace_stack[-1][1]:
                    namespace_stack.pop()

            # Check for namespace declaration
            if before_match[i : i + 9] == "namespace":
                # Check if this is an inline namespace (look backwards for "inline" keyword)
                before_namespace = before_match[max(0, i - 20) : i]
                is_inline = bool(re.search(r"\binline\s+$", before_namespace))

                # Skip inline namespaces unless include_inline is True
                if include_inline or not is_inline:
                    # Extract namespace name
                    rest = before_match[i + 9 :]
                    ns_match = re.match(r"\s+(\w+)\s*\{", rest)
                    if ns_match:
                        ns_name = ns_match.group(1)
                        # Skip excluded namespaces and namespace with ::
                        if ns_name not in excluded_namespaces and "::" not in ns_name:
                            namespace_stack.append((ns_name, brace_depth))

            i += 1

        # Return the innermost nested namespace if any
        if namespace_stack:
            return namespace_stack[-1][0]
        return None

    def _parse_dimensions(self, content: str, system: SystemInfo, file: str):
        """Parse dimension definitions"""
        dim_pattern = (
            r"inline\s+constexpr\s+struct\s+(dim_\w+)(?:\s+final)?\s*:\s*"
            r'base_dimension<(?:"([^"]+)"|symbol_text\{[^}]+\})>\s*\{\}\s+\1\s*;'
        )

        for match in re.finditer(dim_pattern, content):
            dim_name = match.group(1)
            symbol = (
                match.group(2)
                if match.group(2)
                else self._extract_symbol_text(match.group(0))
            )

            dimension = Dimension(
                name=dim_name,
                symbol=symbol,
                namespace=f"mp_units::{system.namespace}",
                file=file,
            )
            system.dimensions.append(dimension)

    def _extract_symbol_text(self, text: str) -> str:
        """Extract symbol from symbol_text{u8"...", "..."}"""
        match = re.search(r'symbol_text\{u8"([^"]+)"', text)
        if match:
            return match.group(1)
        match = re.search(r'symbol_text\{[^,]+,\s*"([^"]+)"', text)
        if match:
            return match.group(1)
        return "?"

    def _parse_quantities(self, content: str, system: SystemInfo, file: str):
        """Parse QUANTITY_SPEC definitions"""
        # Use a simpler pattern and extract the full content manually.
        # MP_UNITS_PHOTOMETRIC_QSPEC defines one spec per photometric condition; it is
        # documented through its photopic default instantiation, which carries the plain name.
        for match in re.finditer(
            r"(MP_UNITS_PHOTOMETRIC_QSPEC|QUANTITY_SPEC)\s*\(", content
        ):
            per_condition = match.group(1) == "MP_UNITS_PHOTOMETRIC_QSPEC"
            # Check if this line is commented out
            line_start = content.rfind("\n", 0, match.start()) + 1
            line_prefix = content[line_start : match.start()].strip()
            if line_prefix.startswith("//"):
                continue

            start = match.end() - 1  # Position of opening '('
            depth = 1
            i = start + 1

            # Find matching closing parenthesis
            while i < len(content) and depth > 0:
                if content[i] == "(":
                    depth += 1
                elif content[i] == ")":
                    depth -= 1
                i += 1

            if depth != 0:
                continue

            # Extract the arguments
            args_str = content[start + 1 : i - 1]
            args = self._split_macro_args(args_str)

            # In condition-parameterized specs the equation refers to other quantities as
            # `X_of<Condition>`; the photopic documentation links to their plain names
            args = [re.sub(r"\b(\w+)_of<Condition>", r"\1", arg) for arg in args]

            if len(args) < 2:
                continue

            qty_name = args[0].strip()
            second_param = args[1].strip()
            third_param = args[2].strip() if len(args) > 2 else None

            # Determine what the second parameter is:
            # - If it starts with 'dim_' → it's a dimension (and this is a kind/root)
            # - If it contains operators, function calls, or parentheses → it's an
            #   equation (and this is a kind/root if no parent)
            # - If it's a simple name (including 'dimensionless') → it's a parent quantity
            # Note: 'dimensionless' is a quantity (kind), not a dimension
            is_dimension = second_param.startswith("dim_")

            # Check for equations: operators, function calls (word followed by '('), or complex expressions
            has_operators = any(
                op in second_param
                for op in [
                    "*",
                    "/",
                    "+",
                    "-",
                    "pow<",
                    "sqrt",
                    "cbrt",
                    "square",
                    "cubic",
                ]
            )
            has_function_call = re.search(r"\w+\s*\(", second_param) is not None

            parent = None
            dimension = None
            equation = None
            # NOTE: is_kind and non_negative are determined by C++ metadata extraction, not parsing
            is_kind = False
            non_negative = False

            if is_dimension:
                dimension = second_param
                # Third param might be an equation
                if (
                    third_param
                    and third_param not in ("strict_kind", "is_kind")
                    and third_param not in ("non_negative", "possibly_negative")
                    and not third_param.startswith(
                        (
                            "quantity_character::",
                            "quantity_tensor_order::",
                            "quantity_field::",
                        )
                    )
                ):
                    equation = third_param
            elif has_operators or has_function_call:
                # Second param is an equation
                equation = second_param
            else:
                # Second param is a parent quantity (including 'dimensionless')
                parent = second_param
                # Third param might be an equation
                if (
                    third_param
                    and third_param not in ("strict_kind", "is_kind")
                    and third_param not in ("non_negative", "possibly_negative")
                    and not third_param.startswith(
                        (
                            "quantity_character::",
                            "quantity_tensor_order::",
                            "quantity_field::",
                        )
                    )
                ):
                    equation = third_param

            quantity = Quantity(
                name=qty_name,
                parent=parent,
                dimension=dimension,
                equation=equation,
                namespace=f"mp_units::{system.namespace}",
                file=file,
                is_kind=is_kind,
                non_negative=non_negative,
                per_condition=per_condition,
            )
            system.quantities.append(quantity)

    def _split_macro_args(self, args_str: str) -> List[str]:
        """Split macro arguments respecting nested brackets"""
        args = []
        current = []
        depth = 0
        angle_depth = 0

        for char in args_str:
            if char == "(" or char == "{":
                depth += 1
                current.append(char)
            elif char == ")" or char == "}":
                depth -= 1
                current.append(char)
            elif char == "<":
                angle_depth += 1
                current.append(char)
            elif char == ">":
                angle_depth -= 1
                current.append(char)
            elif char == "," and depth == 0 and angle_depth == 0:
                args.append("".join(current))
                current = []
            else:
                current.append(char)

        if current:
            args.append("".join(current))

        return args

    def _parse_units(
        self,
        content: str,
        system: SystemInfo,
        file: str,
        namespace_to_search: Optional[str] = "auto",
    ):
        """Parse unit definitions from content

        Args:
            content: The content to parse
            system: The system to add units to
            file: The file path
            namespace_to_search: Namespace to look for units in.
                                 "auto" (default) = use system.namespace
                                 None = parse at top level (no namespace filtering)
                                 string = specific namespace to search
        """
        # Determine which namespace to search for
        if namespace_to_search == "auto":
            namespace_to_search = system.namespace

        # Pattern 1a: inline constexpr struct NAME : named_unit<"symbol", ...> {} NAME;
        unit_pattern_simple = (
            r"inline\s+constexpr\s+struct\s+(\w+)(?:\s+final)?\s*:\s*"
            r'named_unit<"([^"]+)",\s*(.+?)>\s*\{\}\s*(\w+)\s*;'
        )

        # Pattern 1b: inline constexpr struct NAME :
        # named_unit<symbol_text{u8"unicode", "ascii"}, ...> {} NAME;
        # Handle optional comments inside symbol_text like /* U+2030 PER MILLE SIGN */
        unit_pattern_text = (
            r"inline\s+constexpr\s+struct\s+(\w+)(?:\s+final)?\s*:\s*"
            r'named_unit<symbol_text\{u8"([^"]+)"(?:\s*/\*[^*]*\*/)?\s*,\s*'
            r'"([^"]+)"\},\s*(.+?)>\s*\{\}\s*(\w+)\s*;'
        )

        # Parse units with symbol_text first
        for match in re.finditer(unit_pattern_text, content, re.DOTALL):
            unicode_symbol = match.group(2)
            ascii_symbol = match.group(3)
            definition_raw = match.group(4)
            var_name = match.group(5)

            # Combine both symbols for display, escaping backticks for markdown
            ascii_escaped = ascii_symbol.replace("`", "\\`")
            symbol = f"{unicode_symbol} ({ascii_escaped})"

            definition = self._extract_template_arg(definition_raw)

            # Skip if inside unit_symbols namespace
            match_pos = match.start()
            before_match = content[:match_pos]
            last_unit_symbols_pos = before_match.rfind("namespace unit_symbols")
            if last_unit_symbols_pos != -1:
                section_after = before_match[last_unit_symbols_pos:]
                open_braces = section_after.count("{")
                close_braces = section_after.count("}")
                if open_braces > close_braces:
                    continue

            # Check namespace filtering
            if namespace_to_search is not None:
                # We're looking for units in a specific namespace (including its subnamespaces)
                if not self._is_in_namespace(content, match_pos, namespace_to_search):
                    continue
            # If namespace_to_search is None, accept all units (no filtering)

            # Determine if base unit
            is_base = "kind_of<" in definition and not any(
                op in definition.split("kind_of<")[0]
                for op in ["*", "/", "+", "-", "pow", "square", "cubic"]
            )

            # Detect nested namespace
            nested_ns = self._get_nested_namespace(
                content,
                match_pos,
                system.namespace if namespace_to_search != None else "",
            )
            full_namespace = (
                f"mp_units::{system.namespace}::{nested_ns}"
                if nested_ns and system.namespace
                else f"mp_units::{system.namespace}" if system.namespace else "mp_units"
            )

            # Detect origin namespace
            origin_ns = self._detect_origin_namespace(
                content, match_pos, system.namespace
            )

            unit = Unit(
                name=var_name,
                symbol=symbol,
                definition=definition,
                namespace=full_namespace,
                file=file,
                is_base=is_base,
                subnamespace=nested_ns,
                origin_namespace=origin_ns,
            )
            system.units.append(unit)

        # Parse units with simple string symbols
        for match in re.finditer(unit_pattern_simple, content, re.DOTALL):
            symbol = match.group(2)
            definition_raw = match.group(3)
            var_name = match.group(4)

            definition = self._extract_template_arg(definition_raw)

            # Skip if inside unit_symbols namespace
            match_pos = match.start()
            before_match = content[:match_pos]
            # Check if we're inside unit_symbols namespace by counting braces
            last_unit_symbols_pos = before_match.rfind("namespace unit_symbols")
            if last_unit_symbols_pos != -1:
                # Count opening and closing braces after the last unit_symbols namespace declaration
                section_after = before_match[last_unit_symbols_pos:]
                open_braces = section_after.count("{")
                close_braces = section_after.count("}")
                if open_braces > close_braces:  # Still inside unit_symbols namespace
                    continue

            # Check namespace filtering
            if namespace_to_search is not None:
                # We're looking for units in a specific namespace (including its subnamespaces)
                if not self._is_in_namespace(content, match_pos, namespace_to_search):
                    continue
            # If namespace_to_search is None, accept all units (no filtering)

            # Determine if base unit (kind_of<> with no equation before it)
            is_base = "kind_of<" in definition and not any(
                op in definition.split("kind_of<")[0]
                for op in ["*", "/", "+", "-", "pow", "square", "cubic"]
            )

            # Detect nested namespace
            nested_ns = self._get_nested_namespace(
                content,
                match_pos,
                system.namespace if namespace_to_search != None else "",
            )
            full_namespace = (
                f"mp_units::{system.namespace}::{nested_ns}"
                if nested_ns and system.namespace
                else f"mp_units::{system.namespace}" if system.namespace else "mp_units"
            )

            # Detect origin namespace (e.g., non_si)
            origin_ns = self._detect_origin_namespace(
                content, match_pos, system.namespace
            )

            unit = Unit(
                name=var_name,
                symbol=symbol,
                definition=definition,
                namespace=full_namespace,
                file=file,
                is_base=is_base,
                subnamespace=nested_ns,
                origin_namespace=origin_ns,
            )
            system.units.append(unit)

        # Pattern 2: inline constexpr auto NAME = expression; (not in unit_symbols)
        auto_pattern = r"inline\s+constexpr\s+auto\s+(\w+)\s*=\s*([^;]+);"

        # Skip unit_symbols namespace for auto patterns - split on namespace declaration, not include
        unit_symbols_ns_match = re.search(r"namespace\s+.*unit_symbols", content)
        if unit_symbols_ns_match:
            main_content = content[: unit_symbols_ns_match.start()]
        else:
            main_content = content

        for match in re.finditer(auto_pattern, main_content):
            var_name = match.group(1)
            definition = match.group(2).strip()

            # Skip if it looks like a constant (handled separately)
            if any(
                keyword in var_name
                for keyword in ["constant", "speed", "mass", "charge"]
            ):
                continue

            # Skip simple aliases for now - they'll be processed later
            if "<" not in definition:
                continue

            # Detect nested namespace
            match_pos = match.start()
            nested_ns = self._get_nested_namespace(
                main_content, match_pos, system.namespace
            )
            full_namespace = (
                f"mp_units::{system.namespace}::{nested_ns}"
                if nested_ns
                else f"mp_units::{system.namespace}"
            )

            # Detect origin namespace (e.g., non_si)
            origin_ns = self._detect_origin_namespace(
                main_content, match_pos, system.namespace
            )

            # This is a unit definition
            unit = Unit(
                name=var_name,
                symbol="",  # Will try to determine from definition
                definition=definition,
                namespace=full_namespace,
                file=file,
                is_base=False,
                subnamespace=nested_ns,
                origin_namespace=origin_ns,
            )
            system.units.append(unit)

        # Pattern 3: using declarations inside subnamespaces (not at top level)
        # e.g., "using codata2018::boltzmann_constant;" inside codata2022 namespace
        using_pattern = r"using\s+([\w:]+)::([\w]+)\s*;"

        for match in re.finditer(using_pattern, content):
            full_namespace = match.group(1)
            unit_name = match.group(2)

            # Skip if importing from std namespace (likely functions)
            if "std" in full_namespace:
                continue

            # Skip if importing from unit_symbols namespace (symbol aliases, not units)
            if "unit_symbols" in full_namespace:
                continue

            # Check namespace filtering (same as other unit parsing)
            match_pos = match.start()
            if namespace_to_search is not None:
                # We're looking for units in a specific namespace (including its subnamespaces)
                if not self._is_in_namespace(content, match_pos, namespace_to_search):
                    continue

            # Check if this using declaration is inside a subnamespace
            subns = self._get_nested_namespace(
                content,
                match_pos,
                system.namespace if namespace_to_search != None else "",
            )

            # Only process using declarations inside subnamespaces (not top level)
            if not subns:
                continue

            # This is importing into a subnamespace - document it there
            # Build the full namespace for this subnamespace
            entity_full_namespace = f"mp_units::{system.namespace}::{subns}"

            # Determine origin namespace - if it doesn't have system prefix, add it
            if "::" not in full_namespace:
                # Simple name like "codata2018" within the same system
                origin_namespace = f"mp_units::{system.namespace}::{full_namespace}"
            else:
                # Qualified name like "si::metre" - add mp_units prefix
                origin_namespace = f"mp_units::{full_namespace}"

            # Check if this is a constant or a unit by searching in the origin namespace
            is_constant = False
            for const in system.constants:
                # Check if this constant is from the origin namespace
                if const.name == unit_name and const.namespace == origin_namespace:
                    is_constant = True
                    # Create an alias constant
                    alias_constant = Constant(
                        name=unit_name,
                        symbol=const.symbol,
                        definition=const.definition,
                        relative_standard_uncertainty=const.relative_standard_uncertainty,
                        standard_uncertainty=const.standard_uncertainty,
                        namespace=entity_full_namespace,
                        file=file,
                        alias_target=f"{full_namespace}::{unit_name}",
                        subnamespace=subns,
                    )
                    system.constants.append(alias_constant)
                    break

            if not is_constant:
                # Create a unit alias
                origin_symbol = ""
                for candidate in system.units:
                    if candidate.name == unit_name and not candidate.is_alias:
                        origin_symbol = candidate.symbol
                        break

                unit = Unit(
                    name=unit_name,
                    symbol=origin_symbol,
                    definition="",
                    namespace=entity_full_namespace,
                    origin_namespace=origin_namespace,
                    file=file,
                    is_alias=True,
                    alias_target=f"{full_namespace}::{unit_name}",
                    subnamespace=subns,
                )
                system.units.append(unit)

    def _extract_template_arg(self, text: str) -> str:
        """Extract template argument by balancing angle brackets"""
        depth = 0
        result = []
        for char in text:
            if char == "<":
                depth += 1
                result.append(char)
            elif char == ">":
                if depth > 0:
                    depth -= 1
                    result.append(char)
                else:
                    break
            else:
                result.append(char)
        return "".join(result).strip()

    _RSU_MARKER = ", relative_uncertainty{"
    _SU_MARKER = ", uncertainty{"

    def _metadata_marker_index(self, definition: str) -> int:
        """Index of the first uncertainty-wrapper argument, or -1 when there is none."""
        indices = [
            idx
            for idx in (
                definition.find(self._RSU_MARKER),
                definition.find(self._SU_MARKER),
            )
            if idx != -1
        ]
        return min(indices) if indices else -1

    def _strip_constant_metadata(self, definition: str) -> str:
        """Drop trailing `named_constant` metadata arguments from a definition.

        Metadata such as `relative_uncertainty{...}` or `uncertainty{...}`
        describes the constant, not how its value is defined, so it gets its own column rather
        than sharing "Definition".
        """
        idx = self._metadata_marker_index(definition)
        return definition[:idx].strip() if idx != -1 else definition

    def _extract_metadata_argument(self, definition: str, marker: str) -> str:
        """Extract the content of an uncertainty-wrapper argument from a raw definition.

        Returns an empty string when the definition does not carry that wrapper.
        """
        idx = definition.find(marker)
        if idx == -1:
            return ""
        inner = definition[idx + len(marker) :]
        depth = 0
        for pos, char in enumerate(inner):
            if char == "{":
                depth += 1
            elif char == "}":
                if depth == 0:
                    return inner[:pos].strip()
                depth -= 1
        return ""

    def _extract_relative_standard_uncertainty(self, definition: str) -> str:
        """Extract the relative standard uncertainty magnitude from a raw constant definition.

        Returns an empty string for a constant that is exact by definition (no such argument).
        """
        return self._extract_metadata_argument(definition, self._RSU_MARKER)

    def _extract_standard_uncertainty(self, definition: str) -> str:
        """Extract the absolute standard uncertainty expression from a raw constant definition.

        Returns an empty string for a constant that is exact by definition (no such argument).
        """
        return self._extract_metadata_argument(definition, self._SU_MARKER)

    def _parse_point_origins(self, content: str, system: SystemInfo, file: str):
        """Parse point origin definitions"""
        # Pattern for absolute and relative point origins:
        # inline constexpr struct NAME : absolute_point_origin<...> {} NAME;
        # inline constexpr struct NAME : relative_point_origin<...> {} NAME;

        origin_pattern = (
            r"inline\s+constexpr\s+struct\s+(\w+)(?:\s+final)?\s*:\s*"
            r"(absolute|relative)_point_origin<(.+?)>\s*\{\}\s*(\w+)\s*;"
        )

        for match in re.finditer(origin_pattern, content, re.DOTALL):
            origin_type = match.group(2)  # 'absolute' or 'relative'
            template_param_raw = match.group(3)
            var_name = match.group(4)

            # Extract template parameter properly (handle nested angle brackets)
            template_param = self._extract_template_arg(template_param_raw)

            # Skip if inside unit_symbols namespace
            match_pos = match.start()
            before_match = content[:match_pos]
            last_unit_symbols_pos = before_match.rfind("namespace unit_symbols")
            if last_unit_symbols_pos != -1:
                section_after = before_match[last_unit_symbols_pos:]
                open_braces = section_after.count("{")
                close_braces = section_after.count("}")
                if open_braces > close_braces:
                    continue

            point_origin = PointOrigin(
                name=var_name,
                origin_type=origin_type,
                definition=template_param,
                namespace=f"mp_units::{system.namespace}",
                file=file,
            )
            system.point_origins.append(point_origin)

    def _parse_prefixes(self, content: str, system: SystemInfo, file: str):
        """Parse prefix template definitions (two-line pattern: class template + variable template)"""
        # Pattern for class template, with an optional requires-clause:
        #   template<PrefixableUnit U> requires(...) struct NAME_ : prefixed_unit<...> {};
        # Followed by: template<PrefixableUnit auto U> constexpr NAME_<...> NAME;

        # First, find all class template definitions
        class_pattern = (
            r"template<PrefixableUnit U>(?:\s+requires\s*\([^;{]*?\))?\s+struct\s+(\w+)_(?:\s+final)?\s*:\s*"
            r'prefixed_unit<(?:symbol_text\{u8"([^"]+)"\s*,\s*"([^"]+)"\}'
            r'|"([^"]+)"),\s*(.+?),\s*U\{\}>\s*\{\}\s*;'
        )

        # Store class template info: name -> (symbol, definition)
        class_templates = {}

        for match in re.finditer(class_pattern, content, re.DOTALL):
            class_name = match.group(1)  # e.g., "kilo"
            unicode_symbol = match.group(2)  # If symbol_text
            ascii_symbol = match.group(3)  # If symbol_text
            simple_symbol = match.group(4)  # If simple string
            definition_raw = match.group(5)

            # Extract clean definition (magnitude)
            definition = self._extract_template_arg(definition_raw.strip())

            # Combine symbols if symbol_text was used
            if unicode_symbol and ascii_symbol:
                ascii_escaped = ascii_symbol.replace("`", "\\`")
                symbol = f"{unicode_symbol} ({ascii_escaped})"
            else:
                symbol = simple_symbol

            class_templates[class_name] = (symbol, definition)

        # Now find variable template definitions and match with class templates
        var_pattern = (
            r"template<PrefixableUnit auto U>\s+constexpr\s+(\w+)_<[^>]+>\s+(\w+)\s*;"
        )

        for match in re.finditer(var_pattern, content):
            class_ref = match.group(1)  # e.g., "kilo"
            var_name = match.group(2)  # e.g., "kilo" (the user-facing name)

            # Look up the class template
            if class_ref in class_templates:
                symbol, definition = class_templates[class_ref]

                prefix = Prefix(
                    name=var_name,
                    symbol=symbol,
                    definition=definition,
                    namespace=f"mp_units::{system.namespace}",
                    file=file,
                )
                system.prefixes.append(prefix)

        # Also handle chrono_point_origin template pattern:
        # template<typename C> struct chrono_point_origin_ :
        #   absolute_point_origin<isq::time> { using clock = C; };
        # template<typename C> constexpr chrono_point_origin_<C> chrono_point_origin;

        # First, find the class template
        chrono_class_pattern = (
            r"template<typename C>\s+struct\s+chrono_point_origin_(?:\s+final)?\s*:\s*"
            r"absolute_point_origin<(.+?)>\s*\{[^}]*\}\s*;"
        )
        chrono_class_match = re.search(chrono_class_pattern, content, re.DOTALL)

        if chrono_class_match:
            template_param = self._extract_template_arg(chrono_class_match.group(1))

            # Now find the variable template
            chrono_var_pattern = (
                r"template<typename C>\s+constexpr\s+"
                r"chrono_point_origin_<C>\s+(\w+)\s*;"
            )
            chrono_var_match = re.search(chrono_var_pattern, content)

            if chrono_var_match:
                var_name = chrono_var_match.group(1)

                # Add it as a point origin (not a prefix)
                point_origin = PointOrigin(
                    name=var_name,
                    origin_type="absolute",
                    definition=template_param,
                    namespace=f"mp_units::{system.namespace}",
                    file=file,
                )
                system.point_origins.append(point_origin)

    def _parse_constants(self, content: str, system: SystemInfo, file: str):
        """Parse named_constant definitions"""
        # Pattern 1: (inline constexpr)? struct NAME :
        # named_constant<symbol_text{u8"unicode", "ascii"}, ...> {} NAME;
        constant_pattern_text = (
            r"(?:inline\s+constexpr\s+)?struct\s+(\w+)(?:\s+final)?\s*:\s*"
            r'named_constant<symbol_text\{u8"([^"]+)"'
            r'(?:\s*/\*[^*]*\*/)?\s*,\s*"([^"]+)"\},\s*(.+?)>\s*\{\}\s*'
            r"(\w+)\s*;"
        )

        # Pattern 2: (inline constexpr)? struct NAME : named_constant<"symbol", ...> {} NAME;
        constant_pattern_simple = (
            r"(?:inline\s+constexpr\s+)?struct\s+(\w+)(?:\s+final)?\s*:\s*"
            r'named_constant<"([^"]+)",\s*(.+?)>\s*\{\}\s*(\w+)\s*;'
        )

        # Parse constants with symbol_text first
        for match in re.finditer(constant_pattern_text, content, re.DOTALL):
            unicode_symbol = match.group(2)
            ascii_symbol = match.group(3)
            definition_raw = match.group(4)
            var_name = match.group(5)

            # Combine both symbols for display, escaping backticks for markdown
            ascii_escaped = ascii_symbol.replace("`", "\\`")
            symbol = f"{unicode_symbol} ({ascii_escaped})"

            definition_full = self._extract_template_arg(definition_raw)
            definition = self._strip_constant_metadata(definition_full)
            rsu = self._extract_relative_standard_uncertainty(definition_full)
            su = self._extract_standard_uncertainty(definition_full)

            # Detect nested namespace (including inline namespaces for proper documentation)
            match_pos = match.start()
            nested_ns = self._get_nested_namespace(
                content,
                match_pos,
                system.namespace if system.namespace else "",
                include_inline=True,
            )
            full_namespace = (
                f"mp_units::{system.namespace}::{nested_ns}"
                if nested_ns and system.namespace
                else f"mp_units::{system.namespace}" if system.namespace else "mp_units"
            )

            constant = Constant(
                name=var_name,
                symbol=symbol,
                definition=definition,
                relative_standard_uncertainty=rsu,
                standard_uncertainty=su,
                namespace=full_namespace,
                file=file,
                subnamespace=nested_ns,
            )
            system.constants.append(constant)

        # Parse constants with simple string symbols
        for match in re.finditer(constant_pattern_simple, content, re.DOTALL):
            symbol = match.group(2)
            definition_raw = match.group(3)
            var_name = match.group(4)

            definition_full = self._extract_template_arg(definition_raw)
            definition = self._strip_constant_metadata(definition_full)
            rsu = self._extract_relative_standard_uncertainty(definition_full)
            su = self._extract_standard_uncertainty(definition_full)

            # Detect nested namespace (including inline namespaces for proper documentation)
            match_pos = match.start()
            nested_ns = self._get_nested_namespace(
                content,
                match_pos,
                system.namespace if system.namespace else "",
                include_inline=True,
            )
            full_namespace = (
                f"mp_units::{system.namespace}::{nested_ns}"
                if nested_ns and system.namespace
                else f"mp_units::{system.namespace}" if system.namespace else "mp_units"
            )

            constant = Constant(
                name=var_name,
                symbol=symbol,
                definition=definition,
                relative_standard_uncertainty=rsu,
                standard_uncertainty=su,
                namespace=full_namespace,
                file=file,
                subnamespace=nested_ns,
            )
            system.constants.append(constant)

    def _parse_aliases(self, content: str, system: SystemInfo, file: str):
        """Parse alias assignments and add them to the appropriate entity collection"""
        # Pattern: inline constexpr auto NAME = other_name;
        # Support Unicode identifiers (e.g., π) and comments between name and =
        alias_pattern = r"inline\s+constexpr\s+auto\s+([\w\u0080-\uFFFF]+)\s*(?:/\*.*?\*/)?\s*=\s*([^;]+);"

        # Skip unit_symbols namespace
        unit_symbols_ns_match = re.search(r"namespace\s+.*unit_symbols", content)
        if unit_symbols_ns_match:
            main_content = content[: unit_symbols_ns_match.start()]
        else:
            main_content = content

        # Map namespace names to system keys (core is stored under "core", not "mp_units")
        namespace_to_system_key = {
            "mp_units": "core",
        }

        for match in re.finditer(alias_pattern, main_content):
            alias_name = match.group(1)
            target_name = match.group(2).strip()

            # Strip leading :: from fully-qualified names (e.g., ::mp_units::pi -> mp_units::pi)
            target_name = re.sub(r"^::", "", target_name)

            # Skip if it has angle brackets (it's a unit definition, not an alias)
            if "<" in target_name:
                continue

            # The namespace the alias is declared in, below the one of the system
            alias_scope = self._get_nested_namespace(
                content,
                match.start(),
                system.namespace if system.namespace else "",
                include_inline=True,
            )

            # Check if target has namespace qualification
            if "::" in target_name:
                # Qualified name - look only in specified system
                target_sys_name = target_name.split("::")[0]
                target_lookup = target_name.split("::")[-1]
                # Map namespace aliases (e.g., "mp_units" -> "core")
                target_sys_key = namespace_to_system_key.get(
                    target_sys_name, target_sys_name
                )
                search_systems = (
                    [self.systems.get(target_sys_key)]
                    if target_sys_key in self.systems
                    else []
                )
            else:
                # Unqualified name - search current system first, then others
                target_lookup = target_name
                search_systems = [system] + [
                    s for s in self.systems.values() if s != system
                ]

            # Resolve the target within one system at a time: an entity of any kind in a
            # nearer system wins over any kind in a farther one. Sweeping all systems per
            # kind instead made `codata::atomic_unit_of_charge = elementary_charge` resolve
            # to the `isq` QUANTITY of that name rather than to codata's own constant.
            target_origin = target_quantity = target_constant = target_unit = None
            for search_system in search_systems:
                if search_system is None:
                    continue
                for origin in search_system.point_origins:
                    if origin.name == target_lookup:
                        target_origin = origin
                        break
                for qty in search_system.quantities:
                    if qty.name == target_lookup:
                        target_quantity = qty
                        break
                # Several sub-namespaces may declare the name, one per CODATA adjustment.
                # As in C++, an unqualified name finds the one declared in the namespace of
                # the alias first, and a name qualified with a sub-namespace the one there.
                scope = (
                    target_name.split("::")[-2]
                    if target_name.count("::") > 1
                    else ("" if "::" in target_name else alias_scope)
                )
                target_constant = self._find_in_scope(
                    search_system.constants, target_lookup, scope, search_system
                )
                target_unit = self._find_in_scope(
                    search_system.units, target_lookup, scope, search_system
                )
                if target_origin or target_quantity or target_constant or target_unit:
                    break
            # within one system, a point origin wins, then a quantity, a constant, a unit
            if target_origin:
                target_quantity = target_constant = target_unit = None
            elif target_quantity:
                target_constant = target_unit = None
            elif target_constant:
                target_unit = None

            if target_origin:
                # Determine the display name for alias_target
                if "::" in target_name:
                    # Qualified name in source - use it as-is
                    alias_target_display = target_name
                else:
                    # Unqualified name - strip namespace if same system
                    target_system_name = target_origin.namespace.replace(
                        "mp_units::", ""
                    )
                    # Handle core system where namespace is just "mp_units"
                    if target_system_name == "mp_units":
                        target_system_name = ""

                    if target_system_name == system.namespace:
                        alias_target_display = target_origin.name
                    else:
                        alias_target_display = (
                            f"{target_system_name}::{target_origin.name}"
                        )

                # Add as an alias point origin (use current system's namespace, not target's)
                alias_origin = PointOrigin(
                    name=alias_name,
                    origin_type=target_origin.origin_type,
                    definition=target_origin.definition,
                    namespace=f"mp_units::{system.namespace}",
                    file=file,
                    alias_target=alias_target_display,
                )
                system.point_origins.append(alias_origin)
                continue

            if target_quantity:
                # Determine the display name for alias_target
                if "::" in target_name:
                    # Qualified name in source - use it as-is
                    alias_target_display = target_name
                else:
                    # Unqualified name - strip namespace if same system
                    target_system_name = target_quantity.namespace.replace(
                        "mp_units::", ""
                    )
                    # Handle core system where namespace is just "mp_units"
                    if target_system_name == "mp_units":
                        target_system_name = ""

                    if target_system_name == system.namespace:
                        alias_target_display = target_quantity.name
                    else:
                        alias_target_display = (
                            f"{target_system_name}::{target_quantity.name}"
                        )

                # Add as an alias quantity
                alias_quantity = Quantity(
                    name=alias_name,
                    parent=target_quantity.parent,
                    dimension=target_quantity.dimension,
                    equation=target_quantity.equation,
                    namespace=f"mp_units::{system.namespace}",
                    file=file,
                    is_kind=target_quantity.is_kind,
                    non_negative=target_quantity.non_negative,
                    alias_target=alias_target_display,
                )
                system.quantities.append(alias_quantity)
                continue

            if target_constant:
                # Determine the display name for alias_target
                if "::" in target_name:
                    # Qualified name in source - use it as-is
                    alias_target_display = target_name
                else:
                    # Unqualified name - strip namespace if same system
                    target_system_name = target_constant.namespace.replace(
                        "mp_units::", ""
                    )
                    # Handle core system where namespace is just "mp_units"
                    if target_system_name == "mp_units":
                        target_system_name = ""

                    if target_system_name == system.namespace:
                        alias_target_display = target_constant.name
                    else:
                        alias_target_display = (
                            f"{target_system_name}::{target_constant.name}"
                        )
                    # A name the system takes from another one with a using-declaration
                    # (`codata` takes `si::si2019::speed_of_light_in_vacuum`) is that entity
                    target_alias = target_constant.alias_target or ""
                    if (
                        "::" in target_alias
                        and target_alias.split("::")[0] in self.systems
                        and target_alias.split("::")[0] != system.namespace
                    ):
                        alias_target_display = target_alias

                # An alias defined inside an inline/nested namespace (e.g. the codata
                # adjustment namespaces) belongs to it, exactly like a regular constant;
                # without this, the three per-adjustment aliases collapse into identical
                # index entries with a dead anchor.
                nested_ns = alias_scope
                full_namespace = (
                    f"mp_units::{system.namespace}::{nested_ns}"
                    if nested_ns and system.namespace
                    else f"mp_units::{system.namespace}"
                )

                # Add as an alias constant. The symbol and the uncertainty are carried over:
                # an alias denotes the very same entity.
                alias_constant = Constant(
                    name=alias_name,
                    symbol=target_constant.symbol,
                    definition=target_constant.definition,
                    relative_standard_uncertainty=target_constant.relative_standard_uncertainty,
                    standard_uncertainty=target_constant.standard_uncertainty,
                    namespace=full_namespace,
                    file=file,
                    subnamespace=nested_ns,
                    alias_target=alias_target_display,
                )
                system.constants.append(alias_constant)
                continue

            if target_unit:
                # Determine the display name for alias_target
                if "::" in target_name:
                    # Qualified name in source - use it as-is
                    alias_target_display = target_name
                else:
                    # Unqualified name - strip namespace if same system
                    target_system_name = target_unit.namespace.replace("mp_units::", "")
                    # Handle core system where namespace is just "mp_units"
                    if target_system_name == "mp_units":
                        target_system_name = ""

                    if target_system_name == system.namespace:
                        alias_target_display = target_unit.name
                    else:
                        alias_target_display = (
                            f"{target_system_name}::{target_unit.name}"
                        )

                # Add as an alias unit (use current system's namespace, not target's)
                # Don't copy origin_namespace/subnamespace - the alias is defined in the current system
                alias_unit = Unit(
                    name=alias_name,
                    symbol=target_unit.symbol,
                    definition=target_unit.definition,
                    namespace=f"mp_units::{system.namespace}",
                    file=file,
                    is_base=target_unit.is_base,
                    subnamespace=None,  # Alias is in current system, not a subnamespace
                    origin_namespace=None,  # Alias is defined here, not inherited from target
                    alias_target=alias_target_display,
                )
                system.units.append(alias_unit)

    def _prefix_order(self, system: SystemInfo, prefix_name: str) -> tuple:
        """Sort key for a prefix: its ladder, then its power.

        Alphabetical order would interleave `atto` with `exa`; a reader scanning
        for the prefix they want expects the SI ladder. The binary prefixes are
        a second ladder rather than points on the first one, so they follow the
        decimal ones instead of being interleaved by magnitude.
        """
        # A system often prefixes with another system's prefixes - IEC uses the
        # SI ones - so fall back to searching every system rather than only
        # this one, where the lookup would fail and everything would sort
        # alphabetically.
        candidates = list(system.prefixes) + [
            prefix
            for other in self.systems.values()
            if other is not system
            for prefix in other.prefixes
        ]
        for prefix in candidates:
            if prefix.name != prefix_name:
                continue
            match = re.search(
                r"mag_power<\s*(\d+)\s*,\s*(-?\d+)\s*>", prefix.definition
            )
            if match:
                base, exponent = int(match.group(1)), int(match.group(2))
                return (1 if base == 2 else 0, exponent)
        return (0, 0)

    @staticmethod
    def _find_in_scope(entities, name: str, scope: str, system: SystemInfo):
        """Entity called `name` as C++ finds it from the sub-namespace `scope` of `system`.

        The one declared in `scope` wins, then one declared in the namespace of the system
        or in an inline sub-namespace of it, then any other.
        """
        candidates = [entity for entity in entities if entity.name == name]
        for entity in candidates:
            if scope and getattr(entity, "subnamespace", "") == scope:
                return entity
        for entity in candidates:
            subns = getattr(entity, "subnamespace", "")
            if not subns or subns in system.inline_subnamespaces:
                return entity
        return candidates[0] if candidates else None

    @staticmethod
    def _find_unit(system: SystemInfo, unit_ref: str) -> Optional[Unit]:
        """Unit that `unit_ref` names when written in the namespace of `system`.

        Several sub-namespaces may declare the same name (`usc::acre` and
        `usc::survey1893::acre`). As in C++, a reference qualified with a sub-namespace
        names the unit declared there, and any other one names the unit declared in the
        namespace of the system or in an inline sub-namespace of it.
        """
        parts = unit_ref.split("::")
        candidates = [unit for unit in system.units if unit.name == parts[-1]]
        if len(parts) > 1:
            for unit in candidates:
                if unit.subnamespace == parts[-2]:
                    return unit
        for unit in candidates:
            if (
                not unit.subnamespace
                or unit.subnamespace in system.inline_subnamespaces
            ):
                return unit
        return candidates[0] if candidates else None

    def _parse_unit_symbols(
        self, content: str, system: SystemInfo, header_file: str = ""
    ):
        """Parse unit_symbols namespace for short aliases and using declarations"""
        # Find ALL unit_symbols namespace blocks (there can be multiple)
        # Pattern matches: inline constexpr auto NAME = UNIT_REF;
        # But NOT compound expressions like: inline constexpr auto mph = mile / si::hour;
        # Allow qualified names like si::ohm
        symbol_pattern = r"inline\s+constexpr\s+auto\s+(\w+)\s*=\s*([\w:]+)\s*;"
        # A prefixed symbol: `inline constexpr auto qm = quecto<metre>;`. The
        # plain pattern above cannot match these, so they used to be dropped.
        prefixed_pattern = (
            r"inline\s+constexpr\s+auto\s+(\w+)\s*=\s*([\w:]+)\s*<\s*([\w:]+)\s*>\s*;"
        )
        # Pattern for using declarations: using namespace::name;
        using_pattern = r"using\s+([\w:]+)\s*;"

        # SI splits its symbols across two headers: the common ones, and the
        # rest. Which header a symbol came from is what tells a reader whether
        # the cheaper include is enough.
        essential = "essential" in Path(header_file).name
        if header_file and "unit_symbols" in Path(header_file).name:
            include = (
                "mp-units/systems/"
                + Path(header_file)
                .resolve()
                .relative_to(self.systems_dir.resolve())
                .as_posix()
            )
            if essential:
                system.essential_symbols_header = include
            else:
                system.full_symbols_header = include

        for unit_symbols_match in re.finditer(
            r"namespace\s+(?:[\w:]+::)?unit_symbols\s*\{(.*?)\}", content, re.DOTALL
        ):
            symbols_content = unit_symbols_match.group(1)

            # Parse inline constexpr assignments
            for match in re.finditer(symbol_pattern, symbols_content):
                symbol_name = match.group(1)
                unit_ref = match.group(2)

                # Extract just the unit/constant name (strip namespace if present)
                entity_name = unit_ref.split("::")[-1]

                # Try to find as a unit first
                unit = self._find_unit(system, unit_ref)
                found = unit is not None
                if unit and symbol_name not in unit.unit_symbols:
                    unit.unit_symbols.append(symbol_name)

                # If not found as a unit, try to find as a constant
                # Only match constants from inline namespaces (or no subnamespace)
                # since unqualified names in unit_symbols resolve to inline namespace
                if not found:
                    for constant in system.constants:
                        if constant.name == entity_name:
                            # Only match if this constant is in an inline subnamespace or has no subnamespace
                            if (
                                not constant.subnamespace
                                or constant.subnamespace in system.inline_subnamespaces
                            ):
                                if symbol_name not in constant.unit_symbols:
                                    constant.unit_symbols.append(symbol_name)
                                break  # Only match the first eligible constant

            # Parse prefixed assignments
            for match in re.finditer(prefixed_pattern, symbols_content):
                symbol_name = match.group(1)
                prefix_name = match.group(2).split("::")[-1]
                unit = self._find_unit(system, match.group(3))
                if unit:
                    entry = (
                        self._prefix_order(system, prefix_name),
                        prefix_name,
                        symbol_name,
                        essential,
                    )
                    if entry not in unit.prefixed_symbols:
                        unit.prefixed_symbols.append(entry)

            # Parse using declarations (e.g., using si::unit_symbols::cm;)
            for match in re.finditer(using_pattern, symbols_content):
                qualified_name = match.group(1)
                parts = qualified_name.split("::")

                # Check if this is a using declaration from another system's unit_symbols
                if len(parts) >= 2 and parts[-2] == "unit_symbols":
                    # This is like: using si::unit_symbols::cm;
                    symbol_name = parts[-1]  # e.g., "cm"
                    source_namespace = parts[0]  # e.g., "si"

                    # Find the definition of this symbol in the source system's unit_symbols
                    source_system = self.systems.get(source_namespace)
                    if source_system:
                        # Look for this symbol's definition in the source system's files
                        symbol_definition = None
                        for file in source_system.files:
                            if file.exists():
                                file_content = file.read_text()
                                # Match: inline constexpr auto cm = centi<metre>;
                                symbol_def_pattern = (
                                    rf"inline\s+constexpr\s+auto\s+"
                                    rf"{re.escape(symbol_name)}\s*=\s*([\w<>:]+)\s*;"
                                )
                                symbol_def_match = re.search(
                                    symbol_def_pattern, file_content
                                )
                                if symbol_def_match:
                                    symbol_definition = symbol_def_match.group(
                                        1
                                    )  # e.g., "centi<metre>"
                                    break

                        if symbol_definition:
                            # Now find the unit in the current system that matches this definition
                            # Strip namespace prefixes from definition for matching
                            clean_definition = re.sub(
                                r"\b[\w]+::", "", symbol_definition
                            )

                            for unit in system.units:
                                # Clean the unit definition too
                                clean_unit_def = re.sub(
                                    r"\b[\w]+::", "", unit.definition
                                )
                                if (
                                    clean_unit_def == clean_definition
                                    or unit.definition == symbol_definition
                                ):
                                    if symbol_name not in unit.unit_symbols:
                                        unit.unit_symbols.append(symbol_name)
                                    break
                else:
                    # Simple using declaration like: using si::ohm;
                    entity_name = parts[-1]
                    # Try to find as a unit first
                    unit = self._find_unit(system, qualified_name)
                    found = unit is not None
                    if unit and entity_name not in unit.unit_symbols:
                        unit.unit_symbols.append(entity_name)
                    # If not found as a unit, try as a constant
                    if not found:
                        for constant in system.constants:
                            if constant.name == entity_name:
                                if entity_name not in constant.unit_symbols:
                                    constant.unit_symbols.append(entity_name)
                                break

    def _parse_using_declarations(self, content: str, system: SystemInfo, file: str):
        """Parse using declarations for imported units (excluding math functions)

        Only processes using declarations at the top level of the system namespace.
        Using declarations inside subnamespaces (like codata2022::boltzmann_constant)
        are handled separately by _parse_units.
        """
        using_pattern = r"using\s+([\w:]+)::([\w]+)\s*;"

        # Map sub-namespaces to their parent systems
        # non_si is defined at mp_units level but documented with SI
        namespace_to_system = {
            "non_si": "si",
        }

        for match in re.finditer(using_pattern, content):
            full_namespace = match.group(1)
            unit_name = match.group(2)

            # Skip if importing from std namespace (likely functions)
            if "std" in full_namespace:
                continue

            # Skip if importing from unit_symbols namespace (symbol aliases, not units)
            if "unit_symbols" in full_namespace:
                continue

            # Check if this using declaration is inside a subnamespace
            # by looking at the context before the match
            subns = self._get_nested_namespace(content, match.start(), system.namespace)

            # Skip using declarations inside subnamespaces - they'll be handled by _parse_units
            if subns:
                continue

            # Extract the source system from the namespace
            # e.g., "si" from "si" or "si::non_si" from "si::non_si"
            source_system = full_namespace.split("::")[0]

            # Map sub-namespace to parent system if needed
            if source_system in namespace_to_system:
                source_system = namespace_to_system[source_system]

            # Skip self-references (e.g., "using cgs::erg" within the cgs system)
            if source_system == system.namespace:
                continue

            system.imported_systems.add(source_system)

            # The target may be a constant rather than a unit (e.g. `using codata::G` in IAU).
            # Constants are parsed before units, so the source system already knows its own.
            # Where several adjustments declare the same name, the last one wins, since an
            # unqualified import resolves through the `inline` (most recent) namespace.
            source = self.systems.get(source_system)
            imported_constant = None
            if source is not None:
                for const in source.constants:
                    if const.name == unit_name:
                        imported_constant = const
            if imported_constant is not None:
                system.constants.append(
                    Constant(
                        name=unit_name,
                        symbol=imported_constant.symbol,
                        definition=f"using {full_namespace}::{unit_name}",
                        relative_standard_uncertainty=imported_constant.relative_standard_uncertainty,
                        standard_uncertainty=imported_constant.standard_uncertainty,
                        namespace=f"mp_units::{system.namespace}",
                        file=file,
                        alias_target=f"{full_namespace}::{unit_name}",
                    )
                )
                continue

            # An alias denotes the very same unit, so it carries that unit's symbol. The short
            # `unit_symbols` name is deliberately not carried: that one belongs to this system's
            # `unit_symbols` namespace and is filled in only if this system declares it.
            imported_symbol = ""
            if source is not None:
                for candidate in source.units:
                    if candidate.name == unit_name and not candidate.is_alias:
                        imported_symbol = candidate.symbol
                        break

            unit = Unit(
                name=unit_name,
                symbol=imported_symbol,
                definition="",
                namespace=f"mp_units::{system.namespace}",
                origin_namespace=f"mp_units::{full_namespace}",
                file=file,
                is_alias=True,
                alias_target=f"{full_namespace}::{unit_name}",
            )
            system.units.append(unit)

    def _parse_using_namespace_directives(
        self, content: str, system: SystemInfo, file: str
    ):
        """Parse 'using namespace' directives that import entire namespaces as aliases.

        Handles patterns like:
            using namespace ::mp_units::angular;
            using namespace mp_units::angular;

        For each matching system found in self.systems, creates alias entries for
        all entities (dimensions, quantities, units, prefixes, constants, point_origins)
        so they appear in the current system's documentation as aliases.
        """
        # Match: using namespace [::] mp_units :: SYSTEM_NAME ;
        using_ns_pattern = r"using\s+namespace\s+(?:::)?mp_units::(\w+)\s*;"

        for match in re.finditer(using_ns_pattern, content):
            source_ns = match.group(1)  # e.g., "angular"

            # Skip self-references
            if source_ns == system.namespace:
                continue

            # Only process directives at the top level of the system namespace
            # (not inside a nested subnamespace)
            subns = self._get_nested_namespace(content, match.start(), system.namespace)
            if subns:
                continue

            # The source system must already be parsed
            source_system = self.systems.get(source_ns)
            if not source_system:
                continue

            system.imported_systems.add(source_ns)

            # --- Import dimensions ---
            existing_dim_names = {d.name for d in system.dimensions}
            for dim in source_system.dimensions:
                if dim.name not in existing_dim_names:
                    alias_dim = Dimension(
                        name=dim.name,
                        symbol=dim.symbol,
                        namespace=f"mp_units::{system.namespace}",
                        file=file,
                    )
                    system.dimensions.append(alias_dim)

            # --- Import quantities as aliases ---
            existing_qty_names = {q.name for q in system.quantities}
            for qty in source_system.quantities:
                if qty.name not in existing_qty_names:
                    alias_qty = Quantity(
                        name=qty.name,
                        parent=qty.parent,
                        dimension=qty.dimension,
                        equation=qty.equation,
                        namespace=f"mp_units::{system.namespace}",
                        file=file,
                        is_kind=qty.is_kind,
                        non_negative=qty.non_negative,
                        alias_target=f"{source_ns}::{qty.name}",
                        character=(
                            qty.character if hasattr(qty, "character") else "scalar"
                        ),
                    )
                    system.quantities.append(alias_qty)

            # --- Import units as aliases ---
            existing_unit_names = {u.name for u in system.units}
            for unit in source_system.units:
                if unit.name not in existing_unit_names:
                    alias_unit = Unit(
                        name=unit.name,
                        symbol=unit.symbol,
                        unit_symbols=list(unit.unit_symbols),
                        definition=unit.definition,
                        namespace=f"mp_units::{system.namespace}",
                        file=file,
                        is_base=unit.is_base,
                        subnamespace=None,
                        origin_namespace=None,
                        alias_target=f"{source_ns}::{unit.name}",
                    )
                    system.units.append(alias_unit)

            # --- Import prefixes ---
            existing_prefix_names = {p.name for p in system.prefixes}
            for prefix in source_system.prefixes:
                if prefix.name not in existing_prefix_names:
                    alias_prefix = Prefix(
                        name=prefix.name,
                        symbol=prefix.symbol,
                        definition=prefix.definition,
                        namespace=f"mp_units::{system.namespace}",
                        file=file,
                    )
                    system.prefixes.append(alias_prefix)

            # --- Import constants as aliases ---
            existing_const_names = {c.name for c in system.constants}
            for constant in source_system.constants:
                if constant.name not in existing_const_names:
                    alias_const = Constant(
                        name=constant.name,
                        symbol=constant.symbol,
                        unit_symbols=list(constant.unit_symbols),
                        definition=constant.definition,
                        namespace=f"mp_units::{system.namespace}",
                        file=file,
                        alias_target=f"{source_ns}::{constant.name}",
                    )
                    system.constants.append(alias_const)

            # --- Import point origins as aliases ---
            existing_origin_names = {o.name for o in system.point_origins}
            for origin in source_system.point_origins:
                if origin.name not in existing_origin_names:
                    alias_origin = PointOrigin(
                        name=origin.name,
                        origin_type=origin.origin_type,
                        definition=origin.definition,
                        namespace=f"mp_units::{system.namespace}",
                        file=file,
                        alias_target=f"{source_ns}::{origin.name}",
                    )
                    system.point_origins.append(alias_origin)


class DocumentationGenerator:
    """Generates markdown documentation from parsed systems"""

    def __init__(self, parser: SystemsParser, output_dir: Path):
        self.parser = parser
        self.output_dir = output_dir
        self.output_dir.mkdir(parents=True, exist_ok=True)

    @staticmethod
    def _write_auto_generated_header(f):
        """Write auto-generation warning header to a file"""
        f.write("<!-- This file is auto-generated. Do not edit manually. -->\n")
        f.write("<!-- Run: python3 scripts/systems_reference.py --force -->\n\n")

    @staticmethod
    def _get_prefix_magnitude(prefix: Prefix) -> float:
        """Extract magnitude from prefix definition for sorting.

        Parses definitions like 'mag_power<10, 3>' to get 10^3 = 1000.
        Returns 1.0 if parsing fails.
        """
        import re

        match = re.search(r"mag_power<\s*(\d+)\s*,\s*(-?\d+)\s*>", prefix.definition)
        if match:
            base = int(match.group(1))
            exponent = int(match.group(2))
            return base**exponent
        return 1.0

    @staticmethod
    def _get_system_display_name(namespace: str) -> str:
        """Get display name for a system namespace."""
        return system_display_name(namespace)

    def update_properdocs_config(self, properdocs_path: Path):
        """Update properdocs.yml with generated pages"""
        if not properdocs_path.exists():
            print(f"Warning: properdocs.yml not found at {properdocs_path}")
            return

        try:
            content = properdocs_path.read_text()
            ref_start = content.find("  - Reference:")
            if ref_start == -1:
                print("Warning: Could not find Reference section in properdocs.yml")
                return

            ref_end = content.find("\n  - ", ref_start + 1)
            if ref_end == -1:
                ref_end = len(content)

            systems_ref_lines = self._build_systems_reference_yaml()
            systems_ref_start = content.find(
                "      - Systems Reference:", ref_start, ref_end
            )

            if systems_ref_start != -1:
                next_item = ref_end
                for match in re.finditer(
                    r"\n      - [A-Z]", content[systems_ref_start + 1 : ref_end]
                ):
                    next_item = systems_ref_start + 1 + match.start()
                    break

                new_content = (
                    content[:systems_ref_start]
                    + systems_ref_lines.rstrip("\n")
                    + content[next_item:]
                )
            else:
                insert_pos = content.find(
                    "      - Supported Systems Overview:", ref_start, ref_end
                )
                if insert_pos == -1:
                    insert_pos = content.find(
                        "      - Cheat Sheet:", ref_start, ref_end
                    )

                if insert_pos != -1:
                    line_end = content.find("\n", insert_pos)
                    new_content = (
                        content[: line_end + 1]
                        + systems_ref_lines
                        + content[line_end + 1 :]
                    )
                else:
                    print("Warning: Could not find insertion point in properdocs.yml")
                    return

            # `properdocs serve` watches its own configuration and reloads on any
            # write, so rewriting identical content would rebuild the site again.
            if new_content == content:
                print("  ✓ properdocs.yml already lists the generated pages")
                return
            properdocs_path.write_text(new_content)
            print("  ✓ Updated properdocs.yml with generated pages")

        except Exception as e:
            print(f"Warning: Could not update properdocs.yml: {e}")

    def _build_systems_reference_yaml(self):
        """Build the YAML text for Systems Reference section"""
        lines = ["      - Systems Reference:\n"]
        lines.append(
            "          - Systems Reference: reference/systems_reference/index.md\n"
        )
        lines.append("          - Systems:\n")

        for namespace in sorted(self.parser.systems.keys()):
            system = self.parser.systems[namespace]
            # a system may consist of constants alone (e.g. `codata`), and it still gets a page
            if not (
                system.units
                or system.dimensions
                or system.quantities
                or system.constants
            ):
                continue

            display_name = self._get_system_display_name(namespace)
            lines.append(
                f"              - {display_name}: reference/systems_reference/systems/{namespace}.md\n"
            )

        # Add index pages after Systems
        lines.append(
            "          - Dimensions: reference/systems_reference/dimensions_index.md\n"
        )
        lines.append(
            "          - Quantities: reference/systems_reference/quantities_index.md\n"
        )
        lines.append(
            "          - Prefixes: reference/systems_reference/prefixes_index.md\n"
        )
        lines.append("          - Units: reference/systems_reference/units_index.md\n")
        lines.append(
            "          - Constants: reference/systems_reference/constants_index.md\n"
        )
        lines.append(
            "          - Point Origins: reference/systems_reference/point_origins_index.md\n"
        )

        # Add Quantity Hierarchies section
        lines.append("          - Quantity Hierarchies:\n")
        lines.append(
            "              - Quantity Hierarchies: reference/systems_reference/hierarchies/index.md\n"
        )

        # Collect all root quantities with their systems
        root_to_systems = defaultdict(list)  # root_name -> [system_namespaces]
        for namespace in sorted(self.parser.systems.keys()):
            system = self.parser.systems[namespace]
            if system.quantities:
                for qty in system.quantities:
                    # Check if root using C++ extracted parent
                    is_root = (
                        hasattr(qty, "parent_from_cpp")
                        and qty.parent_from_cpp == "<root>"
                    )
                    if is_root:
                        root_to_systems[qty.name].append(namespace)

        # Add hierarchy pages with system names if multiple systems have same root
        for root_name in sorted(root_to_systems.keys()):
            systems = root_to_systems[root_name]
            # dimensionless is always cross-system
            if root_name == "dimensionless":
                lines.append(
                    f"              - {root_name}: reference/systems_reference/hierarchies/{root_name}.md\n"
                )
            elif len(systems) == 1:
                lines.append(
                    f"              - {root_name}: reference/systems_reference/hierarchies/{root_name}.md\n"
                )
            else:
                # Multiple systems: add with system name suffix in TOC
                for ns in sorted(systems):
                    lines.append(
                        f"              - {root_name} ({ns}): "
                        f"reference/systems_reference/hierarchies/{root_name}_{ns}.md\n"
                    )

        return "".join(lines)

    def generate_systems_index(self):
        """Generate the main systems index page"""
        output_file = self.output_dir / "index.md"

        with open(output_file, "w") as f:
            self._write_auto_generated_header(f)
            f.write("# Systems Reference\n\n")
            f.write(
                "Automatically generated reference documentation "
                "for all **mp-units** systems.\n\n"
            )
            f.write("## Indexes\n\n")
            f.write("- [Dimensions](dimensions_index.md) - All base dimensions\n")
            f.write("- [Quantities](quantities_index.md) - All quantities\n")
            f.write("- [Prefixes](prefixes_index.md) - All prefixes\n")
            f.write("- [Units](units_index.md) - All units\n")
            f.write("- [Constants](constants_index.md) - All constants\n")
            f.write("- [Point Origins](point_origins_index.md) - All point origins\n")
            f.write(
                "- [Quantity Hierarchies](hierarchies/index.md) - ISQ quantity type hierarchies\n\n"
            )
            f.write("## Systems\n\n")

            # Write table header
            f.write(
                "| System | Dimensions | Quantities | Prefixes | Units | Constants | Point Origins |\n"
            )
            f.write(
                "|--------|:----------:|:----------:|:--------:|:-----:|:---------:|:-------------:|\n"
            )

            for namespace in sorted(self.parser.systems.keys()):
                system = self.parser.systems[namespace]
                display = self._get_system_display_name(namespace)
                dims = len(system.dimensions)
                qtys = len(system.quantities)
                units = len(system.units)
                prefixes = len(system.prefixes)
                constants = len(system.constants)
                origins = len(system.point_origins)

                # Format counts with em-dash for zero
                dims_str = str(dims) if dims else "—"
                qtys_str = str(qtys) if qtys else "—"
                units_str = str(units) if units else "—"
                prefixes_str = str(prefixes) if prefixes else "—"
                constants_str = str(constants) if constants else "—"
                origins_str = str(origins) if origins else "—"

                f.write(
                    f"| [{display}](systems/{namespace}.md) | {dims_str} | "
                    f"{qtys_str} | {prefixes_str} | {units_str} | {constants_str} | {origins_str} |\n"
                )

    def generate_dimensions_index(self):
        """Generate alphabetical dimensions index"""
        output_file = self.output_dir / "dimensions_index.md"

        all_dimensions = []
        for sys_key, system in self.parser.systems.items():
            for dim in system.dimensions:
                display_ns = system.namespace if system.namespace else "mp_units"
                all_dimensions.append((dim.name, dim.symbol, display_ns, sys_key))

        with open(output_file, "w") as f:
            self._write_auto_generated_header(f)
            f.write("# Dimensions Index\n\n")
            f.write("Alphabetical list of all base dimensions.\n\n")

            # Sort by name first, then namespace
            for name, symbol, display_ns, sys_key in sorted(
                all_dimensions, key=lambda x: (x[0], x[2])
            ):
                f.write(f"- [{name} ({display_ns})](systems/{sys_key}.md#{name})\n")

            f.write(f"\n**Total dimensions:** {len(all_dimensions)}\n")

    def generate_quantities_index(self):
        """Generate alphabetical quantities index"""
        output_file = self.output_dir / "quantities_index.md"

        all_quantities = []
        for sys_key, system in self.parser.systems.items():
            for qty in system.quantities:
                # Use "mp_units" for empty namespace (core system)
                display_ns = system.namespace if system.namespace else "mp_units"
                all_quantities.append((qty.name, sys_key, display_ns))

        with open(output_file, "w") as f:
            self._write_auto_generated_header(f)
            f.write("# Quantities Index\n\n")
            f.write("Alphabetical list of all quantities.\n\n")

            # Sort by name first, then system key
            for name, sys_key, display_ns in sorted(
                all_quantities, key=lambda x: (x[0], x[1])
            ):
                f.write(f"- [`{name}` ({display_ns})](systems/{sys_key}.md#{name})\n")

            f.write(f"\n**Total quantities:** {len(all_quantities)}\n")

    def generate_units_index(self):
        """Generate alphabetical units index"""
        output_file = self.output_dir / "units_index.md"

        all_units = []

        for sys_key, system in self.parser.systems.items():
            for unit in system.units:
                # Determine display namespace:
                # - For imported units (aliases) in subnamespaces, show system::subnamespace
                # - For imported units at top level, show the current system (where it's available)
                # - For units defined in this system, show the full namespace including subnamespace
                if unit.subnamespace and unit.is_alias:
                    # Imported unit in a subnamespace - show full path
                    display_namespace = f"{sys_key}::{unit.subnamespace}"
                elif unit.is_alias:
                    # Imported unit at top level - show the system where it's available
                    display_namespace = sys_key
                elif unit.origin_namespace:
                    # Use origin_namespace which includes subnamespace
                    display_namespace = unit.origin_namespace.replace("mp_units::", "")
                else:
                    # Fallback: extract from namespace
                    full_ns = unit.namespace.replace("mp_units::", "")
                    display_namespace = full_ns if full_ns else "mp_units"

                all_units.append((unit.name, sys_key, display_namespace, unit))

        with open(output_file, "w") as f:
            self._write_auto_generated_header(f)
            f.write("# Units Index\n\n")
            f.write("Alphabetical list of all units.\n\n")

            # Sort by unit name first, then full namespace
            for name, sys_key, full_ns, unit in sorted(
                all_units, key=lambda x: (x[0], x[2])
            ):
                # Link to the system where the unit is available (sys_key)
                # This matches the linkification behavior where unqualified references
                # in a system link locally when the unit is available there
                target_sys = sys_key

                # Determine anchor - include subnamespace prefix if present
                subns_prefix = None
                # For imported units in subnamespaces, use the subnamespace (WHERE available)
                if unit.subnamespace and unit.is_alias:
                    subns_prefix = unit.subnamespace
                elif unit.origin_namespace:
                    parts = unit.origin_namespace.replace("mp_units::", "").split("::")
                    if len(parts) > 1:
                        subns_prefix = parts[-1]
                elif unit.subnamespace:
                    subns_prefix = unit.subnamespace

                anchor = f"{subns_prefix}-{name}" if subns_prefix else name
                f.write(f"- [`{name}` ({full_ns})](systems/{target_sys}.md#{anchor})\n")

            f.write(f"\n**Total units:** {len(all_units)}\n")

    def generate_cross_system_hierarchies(self):
        """Generate quantity hierarchies (separate files when same root exists in multiple systems)
        Returns the number of hierarchy files generated.
        """
        hierarchies_dir = self.output_dir / "hierarchies"
        hierarchies_dir.mkdir(exist_ok=True)

        # Clean up old hierarchy files
        for old_file in hierarchies_dir.glob("*.md"):
            if old_file.name != "index.md":
                old_file.unlink()

        # Collect all root quantities by (name, namespace)
        root_to_systems = defaultdict(list)  # root_name -> [(system_namespace, system)]
        hierarchy_count = 0

        for namespace, system in self.parser.systems.items():
            if not system.quantities:
                continue

            # Check if this system has dimensionless children
            has_dimensionless_children = any(
                hasattr(q, "parent_from_cpp") and q.parent_from_cpp == "dimensionless"
                for q in system.quantities
            )

            if has_dimensionless_children:
                # Check if dimensionless root already exists in this system
                has_dimensionless_root = any(
                    q.name == "dimensionless"
                    and hasattr(q, "parent_from_cpp")
                    and q.parent_from_cpp == "<root>"
                    for q in system.quantities
                )

                if not has_dimensionless_root:
                    # Add synthetic dimensionless root
                    dimensionless_root = Quantity(
                        name="dimensionless",
                        parent="",
                        dimension="dimensionless",
                        equation="",
                        namespace=f"mp_units::{namespace}",
                        file="",
                        is_kind=True,
                        alias_target="",
                        dimensional_formula="1",
                        character="scalar",
                        kind_of="dimensionless",
                        parent_from_cpp="<root>",
                    )
                    system.quantities.append(dimensionless_root)

            # Find roots - use C++ extracted parent only, skip aliases
            for qty in system.quantities:
                # Skip aliases - they should not be counted as roots
                if qty.alias_target:
                    continue

                is_root = False
                if hasattr(qty, "parent_from_cpp"):
                    is_root = (
                        qty.parent_from_cpp == "<root>" or qty.parent_from_cpp == ""
                    )

                if is_root:
                    root_to_systems[qty.name].append((namespace, system))

        # Decide how to generate files for each root name
        for root_name in sorted(root_to_systems.keys()):
            systems_info = root_to_systems[root_name]

            # Special case: dimensionless is always cross-system
            if root_name == "dimensionless":
                self._generate_hierarchy_file(
                    hierarchies_dir / "dimensionless.md",
                    root_name,
                    systems_info,
                    cross_system=True,
                )
                hierarchy_count += 1
            # If only one system has this root, create single file
            elif len(systems_info) == 1:
                namespace, system = systems_info[0]
                hierarchy_file = hierarchies_dir / f"{root_name}.md"
                self._generate_hierarchy_file(
                    hierarchy_file, root_name, [(namespace, system)], cross_system=False
                )
                hierarchy_count += 1
            # Multiple systems have roots with same name: create separate files for each
            else:
                for namespace, system in systems_info:
                    hierarchy_file = hierarchies_dir / f"{root_name}_{namespace}.md"
                    self._generate_hierarchy_file(
                        hierarchy_file,
                        root_name,
                        [(namespace, system)],
                        cross_system=False,
                    )
                    hierarchy_count += 1

        return hierarchy_count

    # documentation chapters explaining each trait (paths relative to `systems/<ns>.md`)
    _TRAIT_DOCS = {
        "kind": "../../../users_guide/framework_basics/systems_of_quantities.md#modeling-a-quantity-kind",
        "≥ 0": "../../../users_guide/framework_basics/systems_of_quantities.md#non-negative-quantities",
        "per condition": "../../../users_guide/systems/isq.md#photometric-conditions",
    }

    @classmethod
    def _format_traits(
        cls, *, is_kind: bool, non_negative: bool, per_condition: bool
    ) -> str:
        """Render the Traits cell, linking each trait to the chapter that explains it"""
        return "<br>".join(
            f"[{trait}]({cls._TRAIT_DOCS[trait]})"
            for trait, on in (
                ("kind", is_kind),
                ("≥ 0", non_negative),
                ("per condition", per_condition),
            )
            if on
        )

    def _opposite_traits(self, qty: Quantity, system) -> str:
        """Render the declared opposites of a quantity, from either side of `opposite_of`"""
        qualified = f"{qty.namespace.replace('mp_units::', '')}::{qty.name}"
        partners = [qty.declared_opposite] if qty.declared_opposite else []
        for other_system in self.parser.systems.values():
            for other in other_system.quantities:
                if other.declared_opposite == qualified and not other.alias_target:
                    partners.append(
                        f"{other.namespace.replace('mp_units::', '')}::{other.name}"
                    )
        link = "../../../users_guide/framework_basics/systems_of_quantities.md#opposite-quantities"
        return "<br>".join(
            f"[opposite]({link}) <code>{self._linkify_definition(partner, system)}</code>"
            for partner in sorted(set(partners))
        )

    @staticmethod
    def _ns_display_name(ns: str) -> str:
        """Convert a system namespace key to a human-readable display name"""
        return system_display_name(ns)

    def _generate_hierarchy_file(
        self,
        hierarchy_file: Path,
        root_name: str,
        systems_info: list,
        cross_system: bool,
    ):
        """Generate a single hierarchy file"""
        # Collect all quantities from the primary (root-owning) systems
        all_quantities = []
        primary_namespaces = set()
        for namespace, system in systems_info:
            all_quantities.extend(system.quantities)
            primary_namespaces.add(namespace)

        # Get the root quantity from the first system (they should all be equivalent)
        first_namespace, first_system = systems_info[0]
        root_qty = next(
            (
                q
                for q in first_system.quantities
                if q.name == root_name
                and hasattr(q, "parent_from_cpp")
                and q.parent_from_cpp == "<root>"
            ),
            None,
        )

        if not root_qty:
            return

        # Determine the qualified root name (e.g., "angular::angle")
        qualified_root = (
            f"{first_namespace}::{root_name}" if first_namespace else root_name
        )

        # Augment with quantities from OTHER systems that belong to this hierarchy
        # (identified by hierarchy_root matching the qualified root name)
        extra_namespaces: set[str] = set()
        existing_ids = {id(q) for q in all_quantities}
        for ns, system in self.parser.systems.items():
            if ns in primary_namespaces:
                continue
            for qty in system.quantities:
                if (
                    id(qty) not in existing_ids
                    and not qty.alias_target
                    and hasattr(qty, "hierarchy_root")
                    and qty.hierarchy_root == qualified_root
                ):
                    all_quantities.append(qty)
                    existing_ids.add(id(qty))
                    extra_namespaces.add(ns)

        with open(hierarchy_file, "w") as hf:
            self._write_auto_generated_header(hf)
            hf.write(f"# {root_name} Hierarchy\n\n")

            # List all systems contributing to this hierarchy (primary + extra)
            contributing_namespaces = sorted(
                primary_namespaces | extra_namespaces,
                key=lambda ns: (ns not in primary_namespaces, ns),
            )
            system_names = [self._ns_display_name(ns) for ns in contributing_namespaces]

            if len(system_names) == 1:
                hf.write(f"**System:** {system_names[0]}\n\n")
            else:
                hf.write(f"**Systems:** {', '.join(system_names)}\n\n")

            if root_qty.dimension:
                hf.write(f"**Dimension:** {root_qty.dimension}\n\n")

            # Create qualified names for all quantities (namespace::name, but no prefix for dimensionless)
            qualified_quantities = []
            for qty in all_quantities:
                sys_ns = qty.namespace.replace("mp_units::", "")
                if qty.name == "dimensionless":
                    qualified_name = "dimensionless"
                else:
                    qualified_name = f"{sys_ns}::{qty.name}"
                qualified_quantities.append((qualified_name, qty))

            # Build children map using qualified names - use C++ extracted parent only
            qty_children = defaultdict(list)
            for qualified_name, qty in qualified_quantities:
                parent_name = None
                if (
                    hasattr(qty, "parent_from_cpp")
                    and qty.parent_from_cpp
                    and qty.parent_from_cpp != "<root>"
                ):
                    parent_name = qty.parent_from_cpp

                if parent_name:
                    # Get the qualified parent name
                    if parent_name == "dimensionless":
                        qualified_parent = "dimensionless"
                    else:
                        # C++ parent already includes namespace (e.g., 'isq::length')
                        qualified_parent = parent_name
                    qty_children[qualified_parent].append((qualified_name, qty))

            # Generate Mermaid diagram
            hf.write(
                self._build_mermaid_hierarchy(
                    root_name, qty_children, qualified_quantities
                )
            )

    def generate_hierarchies_overview(self):
        """Generate overview page for all quantity hierarchies"""
        hierarchies_dir = self.output_dir / "hierarchies"
        hierarchies_dir.mkdir(exist_ok=True)
        output_file = hierarchies_dir / "index.md"

        # Collect root quantities grouped by dimensional formula
        dimension_to_roots = defaultdict(
            list
        )  # dimensional_formula -> [qualified_name]

        # Also collect all root names globally to determine if namespace suffix is needed
        global_root_counts = defaultdict(set)  # root_name -> set of namespaces

        for namespace, system in self.parser.systems.items():
            if not system.quantities:
                continue

            for qty in system.quantities:
                # Check if root using C++ extracted parent
                is_root = (
                    hasattr(qty, "parent_from_cpp") and qty.parent_from_cpp == "<root>"
                )
                if is_root:
                    dim_formula = (
                        qty.dimensional_formula
                        if hasattr(qty, "dimensional_formula")
                        and qty.dimensional_formula
                        else "?"
                    )
                    # Create qualified name
                    if qty.name == "dimensionless":
                        qualified_name = "dimensionless"
                    else:
                        qualified_name = f"{namespace}::{qty.name}"
                    dimension_to_roots[dim_formula].append(qualified_name)
                    global_root_counts[qty.name].add(namespace)

        # Build quantity counts for each root by traversing the tree
        root_quantity_counts = {}  # qualified_root_name -> count

        for root_qualified_name in set(
            qname for roots in dimension_to_roots.values() for qname in roots
        ):
            # Find all systems that contribute to this root
            root_name = root_qualified_name.split("::")[-1]

            if root_qualified_name == "dimensionless":
                # Count across all systems
                contributing_namespaces = [
                    ns for ns, sys in self.parser.systems.items() if sys.quantities
                ]
            else:
                # Get namespace from qualified name
                namespace = root_qualified_name.split("::")[0]
                contributing_namespaces = [namespace]

            # Collect all quantities from contributing systems
            all_system_quantities = []
            for ns in contributing_namespaces:
                if ns in self.parser.systems:
                    all_system_quantities.extend(self.parser.systems[ns].quantities)

            # Build parent-child map using qualified names
            qty_children = defaultdict(list)
            qualified_quantities = {}

            for qty in all_system_quantities:
                sys_ns = qty.namespace.replace("mp_units::", "")
                if qty.name == "dimensionless":
                    qname = "dimensionless"
                else:
                    qname = f"{sys_ns}::{qty.name}"
                qualified_quantities[qname] = qty

                # Build parent-child relationships
                if (
                    hasattr(qty, "parent_from_cpp")
                    and qty.parent_from_cpp
                    and qty.parent_from_cpp != "<root>"
                ):
                    parent_name = qty.parent_from_cpp
                    if parent_name == "dimensionless":
                        qualified_parent = "dimensionless"
                    else:
                        qualified_parent = parent_name
                    qty_children[qualified_parent].append(qname)

            # Count all descendants of this root
            def count_tree(node_name):
                count = 1  # Count the node itself
                if node_name in qty_children:
                    for child in qty_children[node_name]:
                        count += count_tree(child)
                return count

            root_quantity_counts[root_qualified_name] = count_tree(root_qualified_name)

        with open(output_file, "w") as f:
            self._write_auto_generated_header(f)
            f.write("# Quantity Hierarchies\n\n")
            f.write(
                "This section contains all quantity hierarchy trees across all systems, "
                "grouped by their dimensional formula to help identify dimensionally "
                "equivalent quantities.\n\n"
            )

            # Sort by: "1" first, then by string length (shortest to longest), then alphabetically, "?" last
            def dim_sort_key(dim_formula):
                if dim_formula == "1":
                    return (0, 0, dim_formula)  # First: dimensionless
                elif dim_formula == "?":
                    return (2, 0, dim_formula)  # Last: unknown
                else:
                    # Sort by length first (base quantities like L, M, T before derived like LT⁻¹)
                    # Then alphabetically for same length
                    return (1, len(dim_formula), dim_formula)

            sorted_dims = sorted(dimension_to_roots.keys(), key=dim_sort_key)
            total_hierarchies = sum(
                len(set(dimension_to_roots[dim])) for dim in sorted_dims
            )

            for idx, dim_formula in enumerate(sorted_dims):
                roots = dimension_to_roots[dim_formula]
                if not roots:
                    continue

                f.write(f"## Dimension: {dim_formula}\n\n")

                # Sort roots and create bullet list with links
                for qualified_name in sorted(set(roots)):
                    # Extract root name and namespace for link
                    root_name = qualified_name.split("::")[-1]

                    # Determine link based on whether there are multiple systems with same root GLOBALLY
                    if root_name == "dimensionless":
                        link = f"[`{qualified_name}`]({root_name}.md)"
                    else:
                        # Check if multiple systems have this root name (globally across all dimensions)
                        if len(global_root_counts[root_name]) > 1:
                            # Multiple systems have this root - use namespace-specific file
                            namespace = qualified_name.split("::")[0]
                            link = f"[`{qualified_name}`]({root_name}_{namespace}.md)"
                        else:
                            link = f"[`{qualified_name}`]({root_name}.md)"

                    # Add quantity count
                    count = root_quantity_counts.get(qualified_name, 1)
                    qty_label = "quantity" if count == 1 else "quantities"
                    f.write(f"- {link} ({count} {qty_label})\n")

                # Add blank line between sections, but not after the last one
                if idx < len(sorted_dims) - 1:
                    f.write("\n")

            f.write(f"\n**Total hierarchies:** {total_hierarchies}\n")

    def generate_point_origins_index(self):
        """Generate alphabetical point origins index"""
        output_file = self.output_dir / "point_origins_index.md"

        all_origins = []
        for system in self.parser.systems.values():
            for origin in system.point_origins:
                # Use system.namespace for display since that's where it's documented
                all_origins.append((origin.name, system.namespace, origin))

        with open(output_file, "w") as f:
            self._write_auto_generated_header(f)
            f.write("# Point Origins Index\n\n")
            f.write("Alphabetical list of all point origins.\n\n")

            # Sort by origin name first, then system namespace
            for name, sys_ns, origin in sorted(all_origins, key=lambda x: (x[0], x[1])):
                f.write(f"- [`{name}` ({sys_ns})](systems/{sys_ns}.md#{name})\n")

            f.write(f"\n**Total point origins:** {len(all_origins)}\n")

    def generate_prefixes_index(self):
        """Generate alphabetical prefixes index"""
        output_file = self.output_dir / "prefixes_index.md"

        all_prefixes = []
        for system in self.parser.systems.values():
            for prefix in system.prefixes:
                # Use system.namespace for display since that's where it's documented
                all_prefixes.append((prefix.name, system.namespace, prefix))

        with open(output_file, "w") as f:
            self._write_auto_generated_header(f)
            f.write("# Prefixes Index\n\n")
            f.write("Alphabetical list of all prefixes.\n\n")

            # Sort by prefix name first, then system namespace
            for name, sys_ns, prefix in sorted(
                all_prefixes, key=lambda x: (x[0], x[1])
            ):
                f.write(f"- [`{name}` ({sys_ns})](systems/{sys_ns}.md#{name})\n")

            f.write(f"\n**Total prefixes:** {len(all_prefixes)}\n")

    def generate_constants_index(self):
        """Generate alphabetical constants index"""
        output_file = self.output_dir / "constants_index.md"

        all_constants = []
        for sys_key, system in self.parser.systems.items():
            for constant in system.constants:
                # Determine display namespace
                # For inline namespaces, only show the qualified version (not the parent namespace access)
                if constant.subnamespace:
                    if system.namespace:
                        display_namespace = (
                            f"{system.namespace}::{constant.subnamespace}"
                        )
                    else:
                        display_namespace = f"mp_units::{constant.subnamespace}"
                else:
                    display_namespace = (
                        system.namespace if system.namespace else "mp_units"
                    )

                all_constants.append(
                    (constant.name, sys_key, display_namespace, constant)
                )

        with open(output_file, "w") as f:
            self._write_auto_generated_header(f)
            f.write("# Constants Index\n\n")
            f.write("Alphabetical list of all constants.\n\n")

            # Sort by constant name first, then display namespace
            for name, sys_key, display_ns, constant in sorted(
                all_constants, key=lambda x: (x[0], x[2])
            ):
                # Determine anchor - include subnamespace prefix if present
                anchor = (
                    f"{constant.subnamespace}-{name}" if constant.subnamespace else name
                )
                f.write(f"- [`{name}` ({display_ns})](systems/{sys_key}.md#{anchor})\n")

            f.write(f"\n**Total constants:** {len(all_constants)}\n")

    def _compute_global_root_counts(self):
        """Compute which root names exist in multiple systems"""
        global_root_counts = defaultdict(set)  # root_name -> set of namespaces

        for namespace, system in self.parser.systems.items():
            for qty in system.quantities:
                is_root = (
                    hasattr(qty, "parent_from_cpp") and qty.parent_from_cpp == "<root>"
                )
                if is_root and not qty.alias_target:
                    global_root_counts[qty.name].add(namespace)

        return global_root_counts

    def _get_hierarchy_filename(self, root_name, system_namespace, global_root_counts):
        """Get the correct hierarchy filename for a root"""
        if root_name == "dimensionless":
            return f"{root_name}.md"
        elif len(global_root_counts[root_name]) > 1:
            # Multiple systems have this root - use namespace-specific file
            return f"{root_name}_{system_namespace}.md"
        else:
            # Only one system has this root - no namespace suffix
            return f"{root_name}.md"

    def generate_per_system_pages(self):
        """Generate individual pages for each system"""
        # Compute global root counts for hierarchy filename determination
        global_root_counts = self._compute_global_root_counts()

        # Create systems subdirectory
        systems_dir = self.output_dir / "systems"
        systems_dir.mkdir(parents=True, exist_ok=True)

        for namespace in sorted(self.parser.systems.keys()):
            system = self.parser.systems[namespace]

            # Create system file in systems subdirectory
            output_file = systems_dir / f"{namespace}.md"

            with open(output_file, "w") as f:
                self._write_auto_generated_header(f)
                # Special case for compound names like isq_angle
                display_name = system_display_name(namespace)
                f.write(f"# {display_name} System\n\n")
                # Core system has empty namespace, meaning mp_units::
                if system.namespace:
                    f.write(f"**Namespace:** `mp_units::{system.namespace}`\n\n")
                else:
                    f.write("**Namespace:** `mp_units`\n\n")

                # Add Module line
                if system.namespace:
                    f.write("**Module:** `mp_units.systems`\n\n")
                else:
                    f.write("**Module:** `mp_units.core`\n\n")

                if system.files:
                    # Check if first file is a primary header (umbrella header at top level)
                    first_file = system.files[0]
                    first_file_str = str(first_file)
                    if "/include/" in first_file_str:
                        first_rel_path = first_file_str.split("/include/", 1)[1]
                    else:
                        first_rel_path = str(
                            first_file.relative_to(
                                first_file.parent.parent.parent.parent
                            )
                        )

                    # Check if it's a primary header (e.g., isq.h, si.h - no subdirectory)
                    is_primary = (
                        "/" not in first_rel_path.split("/systems/", 1)[1]
                        if "/systems/" in first_rel_path
                        else False
                    )

                    if is_primary:
                        # Show primary header inline (like namespace)
                        f.write(f"**Header:** `<{first_rel_path}>`\n")

                        # Show secondary headers if there are any
                        if len(system.files) > 1:
                            f.write("\n**Secondary Headers:**\n\n")
                            # Sort secondary headers alphabetically
                            secondary_headers = []
                            for file in system.files[1:]:
                                file_str = str(file)
                                if "/include/" in file_str:
                                    rel_path = file_str.split("/include/", 1)[1]
                                else:
                                    rel_path = file.relative_to(
                                        file.parent.parent.parent.parent
                                    )
                                secondary_headers.append(str(rel_path))
                            secondary_headers.sort()
                            for rel_path in secondary_headers:
                                f.write(f"- `<{rel_path}>`\n")
                    elif len(system.files) == 1:
                        # Single header, show inline
                        f.write(f"**Header:** `<{first_rel_path}>`\n")
                    else:
                        # Multiple headers at same level, show as list
                        f.write("**Headers:**\n\n")
                        for file in system.files:
                            file_str = str(file)
                            if "/include/" in file_str:
                                rel_path = file_str.split("/include/", 1)[1]
                            else:
                                rel_path = file.relative_to(
                                    file.parent.parent.parent.parent
                                )
                            f.write(f"- `<{rel_path}>`\n")

                # Track if we need a separator before next section
                need_separator = bool(system.files)

                # Dimensions
                if system.dimensions:
                    if need_separator:
                        f.write("\n")
                    f.write("## Dimensions\n\n")
                    f.write("| Name | Symbol |\n")
                    f.write("|------|:------:|\n")
                    for dim in sorted(system.dimensions, key=lambda d: d.name):
                        f.write(
                            f'| <span id="{dim.name}"></span>`{dim.name}` | {dim.symbol} |\n'
                        )
                    need_separator = True

                # Quantities
                if system.quantities:
                    if need_separator:
                        f.write("\n")
                    f.write("## Quantities\n\n")

                    # Helper to add word breaks to long identifiers
                    def add_word_breaks(name: str) -> str:
                        if "_" in name:
                            return name.replace("_", "_<wbr>")
                        return name

                    # Write table of quantities - reordered columns
                    f.write(
                        "| Quantity | Character | Dimension | Traits | "
                        "Kind of | Parent | Equation | Hierarchy |\n"
                    )
                    f.write(
                        "|----------|:---------:|:---------:|:------:"
                        "|:-------:|:------:|----------|:---------:|\n"
                    )
                    for qty in sorted(system.quantities, key=lambda q: q.name):
                        character = (
                            qty.character if hasattr(qty, "character") else "scalar"
                        )
                        # Get dimensional formula
                        dim_formula = (
                            qty.dimensional_formula
                            if hasattr(qty, "dimensional_formula")
                            and qty.dimensional_formula
                            else "—"
                        )

                        if qty.alias_target:
                            # This is an alias - find the target and get its data
                            target_qty = None
                            for q in system.quantities:
                                if q.name == qty.alias_target:
                                    target_qty = q
                                    break

                            if target_qty:
                                # Use hierarchy root from C++ extraction
                                if target_qty.hierarchy_root:
                                    # Extract root namespace and name from hierarchy_root
                                    # e.g., "angular::angle" -> namespace="angular", name="angle"
                                    parts = target_qty.hierarchy_root.split("::")
                                    root_name = parts[-1]
                                    root_namespace = (
                                        parts[0] if len(parts) > 1 else system.namespace
                                    )

                                    if root_name in global_root_counts:
                                        hierarchy_file = self._get_hierarchy_filename(
                                            root_name,
                                            root_namespace,
                                            global_root_counts,
                                        )
                                        hierarchy_link = (
                                            f"[view](../hierarchies/{hierarchy_file})"
                                        )
                                    else:
                                        hierarchy_link = "—"
                                else:
                                    hierarchy_link = "—"
                                # Get character and dimension from target
                                character = (
                                    target_qty.character
                                    if hasattr(target_qty, "character")
                                    else "scalar"
                                )
                                dim_formula = (
                                    target_qty.dimensional_formula
                                    if hasattr(target_qty, "dimensional_formula")
                                    and target_qty.dimensional_formula
                                    else "—"
                                )
                                # Use C++ extracted kind_of from target and linkify it
                                if (
                                    hasattr(target_qty, "kind_of")
                                    and target_qty.kind_of
                                ):
                                    kind_of = f"<code>{self._linkify_definition(target_qty.kind_of, system)}</code>"
                                else:
                                    kind_of = "—"
                                # Use C++ extracted parent from target and linkify it
                                parent_cpp = (
                                    target_qty.parent_from_cpp
                                    if hasattr(target_qty, "parent_from_cpp")
                                    and target_qty.parent_from_cpp
                                    else ""
                                )
                                if parent_cpp and parent_cpp != "<root>":
                                    parent_display = f"<code>{self._linkify_definition(parent_cpp, system)}</code>"
                                else:
                                    parent_display = "—"
                            else:
                                hierarchy_link = "—"
                                kind_of = "—"
                                parent_display = "—"

                            qty_name_display = add_word_breaks(qty.name)
                            traits = self._format_traits(
                                is_kind=bool(target_qty and target_qty.is_kind),
                                non_negative=bool(
                                    target_qty and target_qty.non_negative
                                ),
                                per_condition=bool(
                                    target_qty and target_qty.per_condition
                                ),
                            )
                            if target_qty:
                                opposites = self._opposite_traits(target_qty, system)
                                traits = "<br>".join(
                                    t for t in (traits, opposites) if t
                                )
                            f.write(
                                f'| <span id="{qty.name}"></span><code>{qty_name_display}</code> | '
                                f"{character} | {dim_formula} | {traits} | {kind_of} | "
                                f"{parent_display} | alias to {self._linkify_definition(qty.alias_target, system)} | "
                                f"{hierarchy_link} |\n"
                            )
                        else:
                            # Use hierarchy root from C++ extraction
                            if qty.hierarchy_root:
                                # Extract root namespace and name from hierarchy_root
                                # e.g., "angular::angle" -> namespace="angular", name="angle"
                                parts = qty.hierarchy_root.split("::")
                                root_name = parts[-1]
                                root_namespace = (
                                    parts[0] if len(parts) > 1 else system.namespace
                                )

                                if root_name in global_root_counts:
                                    hierarchy_file = self._get_hierarchy_filename(
                                        root_name, root_namespace, global_root_counts
                                    )
                                    hierarchy_link = (
                                        f"[view](../hierarchies/{hierarchy_file})"
                                    )
                                else:
                                    hierarchy_link = "—"
                            else:
                                hierarchy_link = "—"
                            # Use C++ extracted kind_of and linkify it
                            if hasattr(qty, "kind_of") and qty.kind_of:
                                kind_of = f"<code>{self._linkify_definition(qty.kind_of, system)}</code>"
                            else:
                                kind_of = "—"
                            # Use C++ extracted parent and linkify it
                            parent_cpp = (
                                qty.parent_from_cpp
                                if hasattr(qty, "parent_from_cpp")
                                and qty.parent_from_cpp
                                else ""
                            )
                            if parent_cpp and parent_cpp != "<root>":
                                parent_display = f"<code>{self._linkify_definition(parent_cpp, system)}</code>"
                            else:
                                parent_display = "—"
                            # Normalize and linkify equation
                            if qty.equation:
                                normalized = self._normalize_equation(qty.equation)
                                equation = f"<code>{self._linkify_definition(normalized, system)}</code>"
                            else:
                                equation = "—"
                            qty_name_display = add_word_breaks(qty.name)
                            traits = self._format_traits(
                                is_kind=qty.is_kind,
                                non_negative=qty.non_negative,
                                per_condition=qty.per_condition,
                            )
                            opposites = self._opposite_traits(qty, system)
                            traits = "<br>".join(t for t in (traits, opposites) if t)
                            f.write(
                                f'| <span id="{qty.name}"></span><code>{qty_name_display}</code> | '
                                f"{character} | {dim_formula} | {traits} | {kind_of} | "
                                f"{parent_display} | {equation} | {hierarchy_link} |\n"
                            )
                    need_separator = True

                # Prefixes
                if system.prefixes:
                    if need_separator:
                        f.write("\n")
                    f.write("## Prefixes\n\n")
                    f.write("| Name | Symbol | Definition |\n")
                    f.write("|------|:------:|------------|\n")
                    for prefix in sorted(
                        system.prefixes, key=lambda p: self._get_prefix_magnitude(p)
                    ):
                        definition = prefix.definition.replace("|", "\\|")
                        f.write(
                            f'| <span id="{prefix.name}"></span>`{prefix.name}` | {prefix.symbol} | `{definition}` |\n'
                        )
                    need_separator = True

                # Units - separate non-SI (for SI system only)
                # For SI system: split into regular and non_si sections
                # For other systems: include all units (even if imported from non_si)
                if namespace == "si":
                    # A unit declared in `si/non_si.h` from elsewhere (the dalton, from
                    # `codata`) belongs to the non-SI units as well
                    def is_non_si(u):
                        return bool(
                            (
                                u.origin_namespace
                                and u.origin_namespace.endswith("non_si")
                            )
                            or (u.file and u.file.endswith("si/non_si.h"))
                        )

                    regular_units = [u for u in system.units if not is_non_si(u)]
                    non_si_units = [u for u in system.units if is_non_si(u)]
                else:
                    regular_units = system.units
                    non_si_units = []

                if regular_units:
                    if need_separator:
                        f.write("\n")
                    f.write("## Units\n\n")
                    f.write("| Unit Name | Symbol | unit_symbol | Definition |\n")
                    f.write("|-----------|:------:|:-----------:|------------|\n")

                    # Sort by display name (including subnamespace prefix)
                    def get_unit_display_name(unit):
                        """Get the display name for sorting (includes subnamespace prefix)"""
                        subns_prefix = None
                        # For imported units in subnamespaces, use the subnamespace (WHERE available)
                        if unit.subnamespace and unit.is_alias:
                            subns_prefix = unit.subnamespace
                        elif unit.origin_namespace:
                            parts = unit.origin_namespace.replace(
                                "mp_units::", ""
                            ).split("::")
                            if len(parts) > 1:
                                subns_prefix = parts[-1]
                        elif unit.subnamespace:
                            subns_prefix = unit.subnamespace
                        return (
                            f"{subns_prefix}::{unit.name}"
                            if subns_prefix
                            else unit.name
                        )

                    for unit in sorted(regular_units, key=get_unit_display_name):
                        self._write_unit_row(f, unit, system)

                    need_separator = True

                if non_si_units:
                    if need_separator:
                        f.write("\n")
                    f.write("## Non-SI units (SI Brochure, Table 8)\n\n")
                    f.write("| Unit Name | Symbol | unit_symbol | Definition |\n")
                    f.write("|-----------|:------:|:-----------:|------------|\n")
                    for unit in sorted(non_si_units, key=get_unit_display_name):
                        self._write_unit_row(f, unit, system)
                    f.write("\n")
                    f.write('!!! note "Namespace"\n\n')
                    f.write(
                        "    These units are defined in the `mp_units::non_si` namespace. "
                        "The ones in general use with the SI are also available in the "
                        "`mp_units::si` namespace: "
                        + ", ".join(f"`{name}`" for name in sorted(system.si_reexports))
                        + ".\n"
                    )
                    need_separator = True

                # Prefixed unit symbols
                if any(unit.prefixed_symbols for unit in system.units):
                    if need_separator:
                        f.write("\n")
                    self._write_prefixed_symbols(f, system)
                    need_separator = True

                # Constants
                if system.constants:
                    if need_separator:
                        f.write("\n")
                    f.write("## Constants\n\n")
                    # The uncertainty column is only rendered for a system that actually has
                    # measured constants, so systems of exact-by-definition constants keep the
                    # narrower table.
                    has_uncertainty = any(
                        constant.relative_standard_uncertainty
                        or constant.standard_uncertainty
                        for constant in system.constants
                    )
                    if has_uncertainty:
                        f.write(
                            "| Name | Symbol | unit_symbol | Definition |"
                            " Standard uncertainty |\n"
                        )
                        f.write(
                            "|------|:------:|:------------:|------------|"
                            ":--------------------:|\n"
                        )
                    else:
                        f.write("| Name | Symbol | unit_symbol | Definition |\n")
                        f.write("|------|:------:|:------------:|------------|\n")

                    # Helper to add word breaks to long identifiers
                    def add_word_breaks(name: str) -> str:
                        if "_" in name:
                            return name.replace("_", "_<wbr>")
                        return name

                    # Sort by display name (including subnamespace prefix)
                    def get_constant_display_name(constant):
                        """Get the display name for sorting (includes subnamespace prefix)"""
                        if constant.subnamespace:
                            return f"{constant.subnamespace}::{constant.name}"
                        return constant.name

                    for constant in sorted(
                        system.constants, key=get_constant_display_name
                    ):
                        # Determine display name with subnamespace prefix if present
                        if constant.subnamespace:
                            constant_display = (
                                f"{constant.subnamespace}::{constant.name}"
                            )
                            anchor_id = f"{constant.subnamespace}-{constant.name}"
                        else:
                            constant_display = constant.name
                            anchor_id = constant.name

                        constant_display_with_breaks = add_word_breaks(constant_display)

                        if constant.alias_target:
                            # This is an alias - show reference to original (linkified). The
                            # symbol and the uncertainty are carried over from the imported
                            # constant: an alias denotes the very same entity, so blanking them
                            # would understate what the name provides.
                            alias_target_linked = self._linkify_definition(
                                constant.alias_target, system
                            )
                            if constant.unit_symbols:
                                symbols_display = ", ".join(
                                    f"`{sym}`" for sym in constant.unit_symbols
                                )
                            else:
                                symbols_display = "—"
                            if has_uncertainty:
                                rsu_cell = (
                                    f" {self._uncertainty_cell(constant, system)} |"
                                )
                            else:
                                rsu_cell = ""
                            f.write(
                                f'| <span id="{anchor_id}"></span><code>'
                                f"{constant_display_with_breaks}</code> | "
                                f"{add_word_breaks(constant.symbol) if constant.symbol else '—'} | "
                                f"{symbols_display} | "
                                f"alias to {alias_target_linked} |"
                                f"{rsu_cell}\n"
                            )
                        else:
                            # Format unit_symbols for display
                            if constant.unit_symbols:
                                symbols_display = ", ".join(
                                    f"`{s}`" for s in constant.unit_symbols
                                )
                            else:
                                symbols_display = "—"

                            definition = constant.definition.replace("|", "\\|")
                            # Linkify the definition
                            definition_linked = self._linkify_definition(
                                definition, system
                            )
                            if has_uncertainty:
                                # A "—" is deliberately not "exact": the absence of the
                                # annotation only means it is not declared, and the audit of
                                # measured constants is not complete across all systems.
                                rsu_cell = (
                                    f" {self._uncertainty_cell(constant, system)} |"
                                )
                            else:
                                rsu_cell = ""
                            symbol_display = add_word_breaks(constant.symbol)
                            f.write(
                                f'| <span id="{anchor_id}"></span><code>{constant_display_with_breaks}</code> | '
                                f"{symbol_display} | {symbols_display} | <code>{definition_linked}</code> |"
                                f"{rsu_cell}\n"
                            )

                    if has_uncertainty:
                        f.write(
                            "\nConstants with a standard uncertainty are measured rather"
                            " than exact by definition, and satisfy the"
                            " [`MeasuredConstant`](../../../users_guide/advanced_topics/concepts.md#MeasuredConstant)"
                            " concept. The uncertainty is stated in the form its source"
                            " publishes: an absolute value in the constant's own dimension,"
                            " or a relative one (marked *(relative)*) when only that form is"
                            " published. A `—` means no uncertainty is declared for that"
                            " constant.\n"
                        )

                    # Collect inline subnamespaces used by both units and constants
                    inline_subns_used = set()

                    # Check units for inline namespaces
                    for unit in regular_units:
                        if unit.origin_namespace:
                            parts = unit.origin_namespace.replace(
                                "mp_units::", ""
                            ).split("::")
                            if len(parts) > 1:
                                subns = parts[-1]
                                if subns in system.inline_subnamespaces:
                                    inline_subns_used.add(subns)

                    # Check constants for inline namespaces
                    for constant in system.constants:
                        if (
                            constant.subnamespace
                            and constant.subnamespace in system.inline_subnamespaces
                        ):
                            inline_subns_used.add(constant.subnamespace)

                    # Write admonition if any inline namespaces are used
                    if inline_subns_used:
                        f.write("\n")
                        f.write('!!! note "Inline Namespaces"\n\n')
                        for subns in sorted(inline_subns_used):
                            full_ns = f"mp_units::{namespace}::{subns}"
                            parent_ns = f"mp_units::{namespace}"
                            f.write(
                                f"    The `{full_ns}` namespace is inline in `{parent_ns}`, "
                                f"making its members directly accessible from the parent namespace.\n"
                            )

                    need_separator = True

                # Point Origins
                if system.point_origins:
                    if need_separator:
                        f.write("\n")
                    f.write("## Point Origins\n\n")
                    f.write("| Name | Type | Definition |\n")
                    f.write("|------|:----:|------------|\n")
                    for origin in sorted(system.point_origins, key=lambda o: o.name):
                        if origin.alias_target:
                            # This is an alias - show reference to original (linkified)
                            alias_target_linked = self._linkify_definition(
                                origin.alias_target, system
                            )
                            # As elsewhere, an alias denotes the same entity, so it has the
                            # same kind of origin
                            f.write(
                                f'| <span id="{origin.name}"></span>`{origin.name}` | '
                                f"{origin.origin_type if origin.origin_type else '—'} | "
                                f"alias to {alias_target_linked} |\n"
                            )
                        else:
                            # Regular definition - linkify and wrap in code tags
                            definition = origin.definition.replace("|", "\\|")
                            definition_linked = self._linkify_definition(
                                definition, system
                            )
                            f.write(
                                f'| <span id="{origin.name}"></span>`{origin.name}` | '
                                f"{origin.origin_type} | <code>{definition_linked}</code> |\n"
                            )
                    # Note: Last section, no need_separator update needed

    @staticmethod
    def _unit_anchor_prefix(unit: Unit) -> str | None:
        """Sub-namespace an anchor for `unit` is qualified with, or `None`.

        Every place that emits or resolves a unit anchor has to agree on this, or a
        reference points at an anchor no page defines.
        """
        if unit.subnamespace and unit.is_alias:
            # Imported unit in a subnamespace - the sub-namespace declaring it here is
            # the one the row is anchored under, not the one it was imported from.
            return unit.subnamespace
        if unit.origin_namespace:
            # Extract subnamespace from origin_namespace (e.g., "mp_units::si::si2019" -> "si2019")
            parts = unit.origin_namespace.replace("mp_units::", "").split("::")
            if len(parts) > 1:  # Has a subnamespace
                return parts[-1]  # Last component is the subnamespace
            return None
        return unit.subnamespace

    @classmethod
    def _unit_anchor(cls, unit: Unit) -> str:
        """Anchor ID of `unit` on the page of the system declaring it"""
        subns_prefix = cls._unit_anchor_prefix(unit)
        return f"{subns_prefix}-{unit.name}" if subns_prefix else unit.name

    def _write_prefixed_symbols(self, f, system: SystemInfo):
        """List each unit's prefixed symbols, and say which header carries them.

        Prefix coverage is not uniform, and nothing else in the documentation
        says so: a reader who assumes every unit takes every prefix writes
        `si::unit_symbols::Qcd` and finds out at compile time.
        """
        units = sorted(
            (unit for unit in system.units if unit.prefixed_symbols),
            key=lambda unit: unit.name,
        )
        split = any(
            not essential
            for unit in units
            for _, _, _, essential in unit.prefixed_symbols
        ) and any(
            essential for unit in units for _, _, _, essential in unit.prefixed_symbols
        )

        f.write("## Prefixed unit symbols\n\n")
        f.write(
            "Not every unit has a symbol for every prefix. A combination that is\n"
            "not listed here does not exist, however reasonable it looks.\n\n"
        )

        if split:
            f.write("| Unit | Essential header | Full header adds |\n")
            f.write("|------|------------------|------------------|\n")
        else:
            f.write("| Unit | Prefixed symbols |\n")
            f.write("|------|------------------|\n")

        for unit in units:
            entries = sorted(unit.prefixed_symbols)
            essential = " ".join(
                f"`{symbol}`" for _, _, symbol, is_essential in entries if is_essential
            )
            extra = " ".join(
                f"`{symbol}`"
                for _, _, symbol, is_essential in entries
                if not is_essential
            )
            link = f'<a href="#{self._unit_anchor(unit)}"><code>{unit.name}</code></a>'
            if split:
                f.write(f"| {link} | {essential or '—'} | {extra or '—'} |\n")
            else:
                f.write(f"| {link} | {essential or extra} |\n")

        if split and system.essential_symbols_header and system.full_symbols_header:
            common = system.essential_symbols_header
            full = system.full_symbols_header
            f.write("\n")
            f.write('!!! note "Two headers"\n\n')
            f.write(
                f"    The essential symbols come from `<{common}>`. The rest need\n"
                f"    `<{full}>`, which is more expensive to compile, so include it\n"
                "    only when you need an unusual prefix.\n"
            )

    def _write_unit_row(self, f, unit: Unit, system: SystemInfo):
        """Write a unit table row"""

        # Helper to add word breaks to long identifiers
        def add_word_breaks(name: str) -> str:
            if "_" in name:
                return name.replace("_", "_<wbr>")
            return name

        # Determine the subnamespace prefix to display
        subns_prefix = self._unit_anchor_prefix(unit)

        # Show namespace prefix if it exists
        unit_display = f"{subns_prefix}::{unit.name}" if subns_prefix else unit.name
        unit_display_with_breaks = add_word_breaks(unit_display)

        # Anchor ID should include subnamespace to avoid conflicts
        anchor_id = self._unit_anchor(unit)

        if unit.alias_target:
            # This is an alias - show reference to original (linkified). The symbol comes from
            # the aliased unit, since an alias denotes the same entity; the short `unit_symbols`
            # name is shown only when this system declares one of its own.
            alias_target_linked = self._linkify_definition(unit.alias_target, system)
            if unit.unit_symbols:
                short_symbol = ", ".join(f"`{sym}`" for sym in unit.unit_symbols)
            else:
                short_symbol = "—"
            f.write(
                f'| <span id="{anchor_id}"></span><code>{unit_display_with_breaks}'
                f"</code> | {unit.symbol if unit.symbol else '—'} | {short_symbol} | "
                f"alias to {alias_target_linked} |\n"
            )
        else:
            # Regular definition
            # Handle multiple unit_symbols
            if unit.unit_symbols:
                # Multiple unit_symbols: display as comma-separated list in backticks
                short_symbol = ", ".join(f"`{s}`" for s in unit.unit_symbols)
            else:
                short_symbol = "—"

            symbol = unit.symbol if unit.symbol else "—"

            # Process definition to add namespace prefixes for units from same subnamespace
            definition = self._add_namespace_prefixes_to_definition(unit)

            # The `no_space_before_unit_symbol` tag is a property of the unit, not part of its
            # definition. It may come before or after a point origin, so take it out first and
            # show it on its own line.
            tag_line = ""
            definition, tag_count = re.subn(
                r",\s*no_space_before_unit_symbol\b", "", definition
            )
            if tag_count:
                tag_line = "no_space_before_unit_symbol"

            # Format kind_of constraint - handle multiple patterns:
            # 1. "..., kind_of<...>" (comma before kind_of)
            # 2. "kind_of<...>" (starts with kind_of - e.g., ampere, metre)
            # 3. "kind_of<...>, other" (kind_of followed by comma - e.g., kelvin with origin)
            kind_line = ""

            # Check for pattern: "kind_of<...>, ..." or "kind_of<...>"
            if definition.startswith("kind_of<"):
                # Find the closing > for kind_of
                kind_end = definition.find(">")
                if kind_end != -1:
                    kind_content = definition[
                        8:kind_end
                    ]  # Extract content between kind_of< and >
                    # Linkify the kind content
                    kind_line = f"kind: `{kind_content}`"
                    # Remove the kind_of<...> part (and comma if present)
                    rest = definition[kind_end + 1 :].strip()
                    if rest.startswith(","):
                        rest = rest[1:].strip()
                    definition = rest
            # Check for pattern: "..., kind_of<...>"
            elif ", kind_of<" in definition:
                parts = definition.rsplit(", kind_of<", 1)
                if len(parts) == 2:
                    definition = parts[0].strip()
                    kind_part = parts[1].strip()
                    if kind_part.endswith(">"):
                        kind_content = kind_part[:-1]  # Remove trailing >
                        # Linkify the kind content
                        kind_line = f"kind: `{kind_content}`"

            # Format offset unit origins more clearly (only for the 4 offset units)
            # After extracting kind, check if remaining definition has an origin
            origin_line = ""
            if definition:
                # Check if it's a simple origin identifier (no operators, just a name)
                # This handles kelvin which becomes an origin reference after kind extraction
                if (
                    (
                        "zeroth_" in definition  # deprecated names
                        or definition
                        in [
                            "absolute_zero",
                            "ice_point",
                            "fahrenheit_zero",
                        ]  # current names
                    )
                    and not any(
                        op in definition for op in ["*", "/", "+", "-", "(", ")"]
                    )
                    and ", " not in definition
                ):
                    # Linkify the origin
                    origin_line = f"origin: `{definition}`"
                    definition = ""
                # Check for "unit, origin" pattern (e.g., "kelvin, zeroth_degree_Celsius")
                elif ", " in definition:
                    parts = definition.rsplit(", ", 1)
                    if len(parts) == 2:
                        base_def = parts[0].strip()
                        origin = parts[1].strip()
                        # Check if origin looks like a point origin (not a regular expression with commas)
                        if (
                            "zeroth_" in origin  # deprecated names
                            or "point<" in origin
                            or origin
                            in [
                                "absolute_zero",
                                "ice_point",
                                "fahrenheit_zero",
                            ]  # current names
                        ) and "<" not in origin.replace("point<", ""):
                            definition = base_def
                            # Store origin without backticks - will be linkified later
                            origin_line = f"origin: {origin}"

            # Linkify the main definition (before wrapping in backticks)
            if definition:
                definition = self._linkify_definition(definition, system)
                # Actually, since links have [`text`](url) format, we don't wrap the whole thing
                # definition = f"`{definition}`"  # Don't do this - links already have backticks

            # Linkify kind_line content
            if kind_line:
                # Extract the content after "kind: "
                kind_content = kind_line.replace("kind: ", "").replace("`", "")
                kind_content_linked = self._linkify_definition(kind_content, system)
                kind_line = f"kind: {kind_content_linked}"

            # Linkify origin_line content
            if origin_line:
                # Extract the content after "origin: "
                origin_content = origin_line.replace("origin: ", "").replace("`", "")
                origin_content_linked = self._linkify_definition(origin_content, system)
                origin_line = f"origin: {origin_content_linked}"

            # Build the final definition cell with line breaks
            parts = []
            if definition:
                parts.append(definition)
            if kind_line:
                parts.append(kind_line)
            if origin_line:
                parts.append(origin_line)
            if tag_line:
                parts.append(tag_line)

            # Join parts and escape pipes
            if parts:
                definition_cell = "<br>".join(parts)
                definition_cell = definition_cell.replace("|", "\\|")
                # Wrap in HTML code tags to preserve code font for non-linked parts
                definition_cell = f"<code>{definition_cell}</code>"
            else:
                definition_cell = "—"

            # unit_symbol_cell is already formatted with backticks or em-dash
            f.write(
                f'| <span id="{anchor_id}"></span><code>{unit_display_with_breaks}</code> | {symbol} | '
                f"{short_symbol} | {definition_cell} |\n"
            )

    def _add_namespace_prefixes_to_definition(self, unit: Unit) -> str:
        """Add namespace prefixes to unit references in definition if they're from same subnamespace"""
        if not unit.subnamespace:
            return unit.definition

        definition = unit.definition

        # Find all units in the same system and subnamespace
        system_namespace = unit.namespace.replace(f"::{unit.subnamespace}", "").replace(
            "mp_units::", ""
        )
        system = self.parser.systems.get(system_namespace)

        if not system:
            return definition

        # Get all unit names from the same subnamespace, sorted by length (longest first)
        # to avoid replacing substrings of longer names
        sibling_units = [
            u.name
            for u in system.units
            if u.subnamespace == unit.subnamespace and u.name != unit.name
        ]
        sibling_units.sort(key=len, reverse=True)

        # Replace unit names with prefixed versions using word boundaries
        for sibling_name in sibling_units:
            # Use word boundary pattern to avoid partial matches
            pattern = r"\b" + re.escape(sibling_name) + r"\b"
            replacement = f"{unit.subnamespace}::{sibling_name}"
            definition = re.sub(pattern, replacement, definition)

        return definition

    def _uncertainty_cell(self, constant, system) -> str:
        """Render the "Standard uncertainty" table cell for a constant.

        The declared form is shown as-is: the absolute one is a unit expression in the
        constant's own dimension, while the relative one is a bare magnitude and gets marked
        accordingly. A constant declares at most one of the two.
        """
        if constant.standard_uncertainty:
            return "<code>{}</code>".format(
                self._linkify_definition(
                    constant.standard_uncertainty.replace("|", "\\|"), system
                )
            )
        if constant.relative_standard_uncertainty:
            return "<code>{}</code> *(relative)*".format(
                self._linkify_definition(
                    constant.relative_standard_uncertainty.replace("|", "\\|"), system
                )
            )
        return "—"

    def _linkify_definition(self, definition: str, current_system: SystemInfo) -> str:
        """Convert unit/quantity/origin references in definition to markdown links while preserving code font.

        Converts references like `yard` to [`yard`](#yard) or [`si::metre`](si.md#metre).
        Preserves operators, numbers, and template syntax without linkification.
        """
        if not definition:
            return definition

        # Pattern to match identifiers (including namespace-qualified ones)
        # Matches: word, namespace::word, nested::namespace::word
        # Allow both lowercase and uppercase letters for names like Julian_year and fahrenheit_zero
        # Support Unicode identifiers (e.g., π)
        identifier_pattern = (
            r"\b([a-zA-Z_\u0080-\uFFFF][a-zA-Z0-9_\u0080-\uFFFF]*"
            r"(?:::[a-zA-Z_\u0080-\uFFFF][a-zA-Z0-9_\u0080-\uFFFF]*)*)\b"
        )

        # Collect all possible references from all systems
        all_refs = {}  # name -> (system_namespace, anchor_name)

        # Build priority-aware reference map
        # For the current system, prioritize units from imported systems
        priority_refs = (
            {}
        )  # name -> (system_namespace, anchor_name) for imported systems

        if current_system.imported_systems:
            for imported_sys in current_system.imported_systems:
                if imported_sys in self.parser.systems:
                    imported_system = self.parser.systems[imported_sys]
                    for unit in imported_system.units:
                        if not unit.is_alias:
                            priority_refs[unit.name] = (
                                imported_sys,
                                self._unit_anchor(unit),
                            )

        for sys_ns, system in self.parser.systems.items():
            # Add units
            for unit in system.units:
                # Anchor ID and sub-namespace, computed exactly as the unit table does
                subns_prefix = self._unit_anchor_prefix(unit)
                anchor_id = self._unit_anchor(unit)

                # Determine which system this unit should link to for unqualified references
                # For aliases (imported units), unqualified refs link to the origin system
                origin_link_sys = sys_ns
                if unit.is_alias and unit.origin_namespace:
                    origin_ns = unit.origin_namespace.replace("mp_units::", "")
                    # non_si is documented in si system
                    if origin_ns.startswith("non_si"):
                        origin_link_sys = "si"
                    else:
                        # Try to find the system with this namespace
                        origin_base = origin_ns.split("::")[0]
                        if origin_base in self.parser.systems:
                            origin_link_sys = origin_base

                # For unqualified names, only add if not an alias and not already present
                # For aliases, link to origin system
                if not unit.is_alias and unit.name not in all_refs:
                    all_refs[unit.name] = (sys_ns, anchor_id)
                elif unit.is_alias and unit.name not in all_refs:
                    all_refs[unit.name] = (origin_link_sys, anchor_id)

                # Add qualified names - always link to the system being documented
                # (so iau::astronomical_unit links to iau.md, not si.md). Where several
                # sub-namespaces declare the name, `sys::name` is the unit declared in the
                # namespace of the system or in an inline sub-namespace of it, in whatever
                # order the header declares them.
                qualified = f"{sys_ns}::{unit.name}"
                if (
                    qualified not in all_refs
                    or not subns_prefix
                    or subns_prefix in system.inline_subnamespaces
                ):
                    all_refs[qualified] = (sys_ns, anchor_id)
                # If there's a subnamespace, also add subnamespace::name format
                if subns_prefix:
                    all_refs[f"{subns_prefix}::{unit.name}"] = (sys_ns, anchor_id)
                # Add secondary namespace qualified names
                if unit.secondary_namespaces:
                    for sec_ns in unit.secondary_namespaces:
                        all_refs[f"{sec_ns}::{unit.name}"] = (sys_ns, anchor_id)

            # Add point origins
            for origin in system.point_origins:
                # Only add unqualified name if not already present (first system wins)
                if origin.name not in all_refs:
                    all_refs[origin.name] = (sys_ns, origin.name)
                all_refs[f"{sys_ns}::{origin.name}"] = (sys_ns, origin.name)
                if origin.secondary_namespaces:
                    for sec_ns in origin.secondary_namespaces:
                        all_refs[f"{sec_ns}::{origin.name}"] = (sys_ns, origin.name)

            # Add quantities
            for qty in system.quantities:
                # As for constants: an alias to another system must not claim the name here, or
                # references resolve back to the alias row instead of the defining page.
                if qty.alias_target and "::" in qty.alias_target:
                    target_system = qty.alias_target.split("::")[0]
                    if target_system in self.parser.systems and target_system != sys_ns:
                        continue

                # Only add unqualified name if not already present (first system wins)
                if qty.name not in all_refs:
                    all_refs[qty.name] = (sys_ns, qty.name)
                all_refs[f"{sys_ns}::{qty.name}"] = (sys_ns, qty.name)
                if qty.secondary_namespaces:
                    for sec_ns in qty.secondary_namespaces:
                        all_refs[f"{sec_ns}::{qty.name}"] = (sys_ns, qty.name)

            # Add prefixes
            for prefix in system.prefixes:
                # Prefixes link to their specific anchor
                all_refs[prefix.name] = (sys_ns, prefix.name)
                all_refs[f"{sys_ns}::{prefix.name}"] = (sys_ns, prefix.name)
                if prefix.secondary_namespaces:
                    for sec_ns in prefix.secondary_namespaces:
                        all_refs[f"{sec_ns}::{prefix.name}"] = (sys_ns, prefix.name)

            # Add constants
            for constant in system.constants:
                # An alias to another *system* must not claim the name here: every reference
                # would resolve to this page instead of the defining one, producing a link
                # straight back to the alias row itself. An alias within this system (such as
                # core's `π` for `pi`, or a newer adjustment reusing an older declaration) is
                # documented on this very page, so it stays referenceable.
                if constant.alias_target and "::" in constant.alias_target:
                    target_system = constant.alias_target.split("::")[0]
                    if target_system in self.parser.systems and target_system != sys_ns:
                        continue

                # Compute anchor ID the same way as in the constants table generation
                anchor_id = (
                    f"{constant.subnamespace}-{constant.name}"
                    if constant.subnamespace
                    else constant.name
                )

                # Several subnamespaces may declare the same constant (one per CODATA
                # adjustment). An unqualified or system-qualified reference resolves through the
                # `inline` one, exactly as it does in C++, so an inline declaration replaces an
                # earlier entry of this system while a non-inline one only fills a gap. Entries
                # owned by another system are never overwritten.
                is_inline = (
                    not constant.subnamespace
                    or constant.subnamespace in system.inline_subnamespaces
                )

                def claim(key: str):
                    existing = all_refs.get(key)
                    if existing is None or (is_inline and existing[0] == sys_ns):
                        all_refs[key] = (sys_ns, anchor_id)

                claim(constant.name)

                # Add unit_symbols (like π for pi, or h for planck_constant)
                if constant.unit_symbols:
                    for symbol in constant.unit_symbols:
                        claim(symbol)

                claim(f"{sys_ns}::{constant.name}")
                if constant.subnamespace:
                    all_refs[f"{constant.subnamespace}::{constant.name}"] = (
                        sys_ns,
                        anchor_id,
                    )
                    # Unlike the key above, which another system declaring the same
                    # sub-namespace (`hep` reuses the CODATA ones) may take over
                    all_refs[f"{sys_ns}::{constant.subnamespace}::{constant.name}"] = (
                        sys_ns,
                        anchor_id,
                    )
                if constant.secondary_namespaces:
                    for sec_ns in constant.secondary_namespaces:
                        all_refs[f"{sec_ns}::{constant.name}"] = (sys_ns, anchor_id)

        def replace_identifier(match):
            identifier = match.group(1)

            # Skip keywords and known functions/templates
            skip_words = {
                "mag",
                "mag_ratio",
                "mag_power",
                "pi_c",  # Magnitude constant, not a linkable entity
                "kind_of",
                "kind",
                "square",
                "cubic",
                "pow",
                "sqrt",
                "cbrt",
                "abs",
                "inverse",
                "ratio",
                "power",
                "root",
                "si",
                "isq",
                "iec",
                "usc",
                "cgs",
                "iau",
                "hep",
                "imperial",
                "non_si",
                "typographic",
                "angular",
                "natural",
                "isq_angle",
                "mp_units",
                "mp_units::point",  # Template functions
            }

            if identifier in skip_words:
                return match.group(0)

            # If it's a qualified name, check if we should strip the namespace prefix
            display_text = identifier
            if "::" in identifier:
                parts = identifier.split("::")
                namespace_prefix = "::".join(parts[:-1])
                unqualified_name = parts[-1]

                # Strip namespace if it matches current system
                if namespace_prefix == current_system.namespace:
                    display_text = unqualified_name

            # Helper function to create link with word breaks for long identifiers
            def make_link(text, url):
                # For identifiers with underscores, insert <wbr> at underscores to allow breaking
                # Markdown link text supports HTML, so we can use <wbr> tags in the text
                if "_" in text:
                    # Insert <wbr> after each underscore for better line breaking
                    text_with_breaks = text.replace("_", "_<wbr>")
                    return f"[{text_with_breaks}]({url})"
                else:
                    # Standard markdown link
                    return f"[{text}]({url})"

            # Check if this identifier is a reference we can link
            # First check in current system for the unqualified name
            unqualified_check = (
                identifier.split("::")[-1] if "::" in identifier else identifier
            )

            # A reference qualified with a system (e.g. `si::si2019::planck_constant`) names
            # the system that declares the entity. Resolve it there: this page may carry an
            # alias row for the same name, and that row is anchored under its own
            # sub-namespace, so linking locally would point at the alias, not the definition.
            if "::" in identifier:
                parts = identifier.split("::")
                if len(parts) > 1 and parts[0] in self.parser.systems:
                    # `codata::codata2018::x` names the `x` of that sub-namespace, which
                    # `codata::x` would resolve to the inline one
                    qualified_key = f"{parts[0]}::{parts[-1]}"
                    if identifier in all_refs:
                        qualified_key = identifier
                    if qualified_key in all_refs:
                        target_sys, anchor = all_refs[qualified_key]
                        if target_sys == current_system.namespace:
                            return make_link(display_text, f"#{anchor}")
                        return make_link(display_text, f"{target_sys}.md#{anchor}")

            # Special handling for sub-namespace references (e.g., non_si::day)
            # Look for units where origin_namespace matches the namespace prefix
            if "::" in identifier:
                parts = identifier.split("::")
                if len(parts) == 2:
                    potential_origin_ns = parts[0]
                    entity_name = parts[1]
                    # Check all systems for a unit with this origin_namespace. An alias
                    # re-declares a name the sub-namespace does not own, so it never answers
                    # for it here.
                    for sys_ns, system in self.parser.systems.items():
                        for unit in system.units:
                            # origin_namespace contains full path like "mp_units::non_si"
                            # Check if it ends with the potential_origin_ns
                            if (
                                unit.name == entity_name
                                and not unit.is_alias
                                and unit.origin_namespace
                                and unit.origin_namespace.endswith(potential_origin_ns)
                            ):
                                anchor_id = self._unit_anchor(unit)
                                if sys_ns == current_system.namespace:
                                    return make_link(display_text, f"#{anchor_id}")
                                return make_link(
                                    display_text, f"{sys_ns}.md#{anchor_id}"
                                )
                        # Check point_origins too
                        for origin in system.point_origins:
                            if (
                                origin.name == entity_name
                                and hasattr(origin, "origin_namespace")
                                and origin.origin_namespace
                                and origin.origin_namespace.endswith(
                                    potential_origin_ns
                                )
                            ):
                                # Compute anchor ID (point origins likely don't have subnamespace)
                                anchor_id = origin.name
                                return make_link(
                                    display_text, f"{sys_ns}.md#{anchor_id}"
                                )

            # Build a key to check current system first
            current_sys_key = f"{current_system.namespace}::{unqualified_check}"

            # Special case: dimensionless is only defined in core, never link to self in other systems
            if (
                unqualified_check == "dimensionless"
                and current_system.namespace != "core"
            ):
                # Always link to core for dimensionless
                if "core::dimensionless" in all_refs:
                    return make_link(display_text, "core.md#dimensionless")
                elif "dimensionless" in all_refs:
                    target_sys, anchor = all_refs["dimensionless"]
                    return make_link(display_text, f"{target_sys}.md#{anchor}")

            # Check current system first - if the unit is available here (even as alias), link locally
            if current_sys_key in all_refs:
                # Found in current system - always link to local anchor
                _, anchor = all_refs[current_sys_key]
                return make_link(display_text, f"#{anchor}")

            # Check priority refs (imported systems) for unqualified references
            if unqualified_check in priority_refs:
                target_sys, anchor = priority_refs[unqualified_check]
                if target_sys == current_system.namespace:
                    return make_link(display_text, f"#{anchor}")
                else:
                    return make_link(display_text, f"{target_sys}.md#{anchor}")
            elif identifier in all_refs:
                # Found with full identifier
                target_sys, anchor = all_refs[identifier]

                # Determine if same system or cross-system
                if target_sys == current_system.namespace:
                    # Same system - use anchor link
                    return make_link(display_text, f"#{anchor}")
                else:
                    # Cross-system - use relative link
                    return make_link(display_text, f"{target_sys}.md#{anchor}")

            # If it's a qualified name that wasn't found, try the unqualified name
            # (handles cases like iau::astronomical_unit where the unit is in si)
            if "::" in identifier:
                parts = identifier.split("::")
                unqualified_name = parts[-1]
                if unqualified_name in all_refs:
                    target_sys, anchor = all_refs[unqualified_name]
                    # Use the actual system where the unit is defined
                    if target_sys == current_system.namespace:
                        return make_link(display_text, f"#{anchor}")
                    else:
                        return make_link(display_text, f"{target_sys}.md#{anchor}")

            # Not a linkable reference, return as-is
            return match.group(0)

        # Apply the replacement
        result = re.sub(identifier_pattern, replace_identifier, definition)

        # Add word break opportunities at natural break points to prevent table overflow
        # Only add after operators, not within markdown link syntax
        result = result.replace(" / ", " / <wbr>")
        result = result.replace(" * ", " * <wbr>")

        return result

    def _write_quantity_tree(self, f, qty: Quantity, qty_children: dict, indent: int):
        """Write quantity hierarchy tree recursively"""
        prefix = "  " * indent + ("├─ " if indent > 0 else "")
        kind_marker = " [kind]" if qty.is_kind else ""
        nn_marker = " [non_negative]" if qty.non_negative else ""
        equation_info = f" = {qty.equation}" if qty.equation else ""
        f.write(f"{prefix}{qty.name}{kind_marker}{nn_marker}{equation_info}\n")

        children = sorted(qty_children.get(qty.name, []), key=lambda q: q.name)
        for child in children:
            self._write_quantity_tree(f, child, qty_children, indent + 1)

    def _normalize_equation(self, equation: str) -> str:
        """Normalize equation formatting by ensuring proper spacing around operators"""
        if not equation:
            return equation
        # Add space before * if not already there
        equation = re.sub(r"(\w)(\*)", r"\1 \2", equation)
        # Add space after * if not already there
        equation = re.sub(r"(\*)(\w)", r"\1 \2", equation)
        # Add space before / if not already there
        equation = re.sub(r"(\w)(\/)", r"\1 \2", equation)
        # Add space after / if not already there
        equation = re.sub(r"(\/)(\w)", r"\1 \2", equation)
        return equation

    def _linkify_equation_for_hierarchy(self, equation: str, qty_map: dict) -> str:
        """Linkify quantity identifiers in an equation for Mermaid hierarchy

        Args:
            equation: The equation string (e.g., "velocity / duration")
            qty_map: Dict mapping qualified_name -> Quantity object

        Returns:
            Equation with HTML links for quantity identifiers
        """
        if not equation:
            return equation

        # Pattern to match identifiers (including Unicode)
        identifier_pattern = r"\b([a-zA-Z_\u0080-\uFFFF][a-zA-Z0-9_\u0080-\uFFFF]*)\b"

        def replace_identifier(match):
            identifier = match.group(1)

            # Try to find this identifier in qty_map
            # First try as a simple name (look for any qualified name ending with this identifier)
            for qname, qty in qty_map.items():
                if qty.name == identifier:
                    # Found a match - generate URL
                    if qname == "dimensionless":
                        system_key = "core"
                        qty_name = "dimensionless"
                    else:
                        parts = qname.split("::")
                        system_key = parts[0] if len(parts) > 0 else ""
                        qty_name = parts[-1] if len(parts) > 1 else qname

                    url = f"../../systems/{system_key}/#{qty_name}"
                    return (
                        f'<a href="{url}" '
                        f'style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">'
                        f"{identifier}</a>"
                    )

            # Not a quantity identifier - return as-is
            return identifier

        # Replace all identifiers
        result = re.sub(identifier_pattern, replace_identifier, equation)
        return result

    def _build_mermaid_hierarchy(
        self, root_name: str, qty_children: dict, qualified_quantities: list
    ) -> str:
        """Build Mermaid flowchart for quantity hierarchy using qualified names

        Returns a string containing the mermaid diagram.
        is_kind quantities (below the root) are wrapped in subgraph boxes
        connected to their parent with dotted lines.
        """
        main_lines: list[str] = []  # regular node defs and edges
        subgraph_lines: list[str] = []  # subgraph blocks for is_kind subtrees
        emitted: set[str] = set()  # ids of the nodes drawn in this diagram

        # Build a map of qualified_name -> quantity
        qty_map = {qname: qty for qname, qty in qualified_quantities}

        # Build a map of aliases: target_qualified_name -> [alias_qualified_names]
        aliases_map = defaultdict(list)
        for qname, qty in qualified_quantities:
            if qty.alias_target:
                # Find the target's qualified name
                sys_ns = qty.namespace.replace("mp_units::", "")
                if qty.alias_target == "dimensionless":
                    target_qname = "dimensionless"
                else:
                    target_qname = f"{sys_ns}::{qty.alias_target}"
                aliases_map[target_qname].append(qname)

        def build_label(qualified_name: str) -> str:
            """Build the Mermaid node label (with hyperlink) for a quantity."""
            qty = qty_map.get(qualified_name)
            if not qty:
                return qualified_name

            # Extract system namespace and quantity name for URL generation
            if qualified_name == "dimensionless":
                system_key = "core"
                qty_name = "dimensionless"
            else:
                parts = qualified_name.split("::")
                system_key = parts[0] if len(parts) > 0 else ""
                qty_name = parts[-1] if len(parts) > 1 else qualified_name

            # Generate relative URL to the quantity in the system page
            base_url = f"../../systems/{system_key}/"

            name_display = (
                f'<a href="{base_url}#{qty_name}" '
                f'style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">'
                f"{qualified_name}</a>"
            )

            # Add aliases with individual links
            if qualified_name in aliases_map:
                alias_parts = []
                for alias_qname in sorted(aliases_map[qualified_name]):
                    alias_parts_split = alias_qname.split("::")
                    alias_system = (
                        alias_parts_split[0] if len(alias_parts_split) > 0 else ""
                    )
                    alias_name = (
                        alias_parts_split[-1]
                        if len(alias_parts_split) > 1
                        else alias_qname
                    )
                    alias_url = f"../../systems/{alias_system}/#{alias_name}"
                    alias_parts.append(
                        f'<a href="{alias_url}" '
                        f'style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">'
                        f"{alias_qname}</a>"
                    )
                name_display = name_display + " | " + " | ".join(alias_parts)

            # Format equation with linkified identifiers
            equation = ""
            if qty.equation:
                normalized_eq = self._normalize_equation(qty.equation)
                linkified_eq = self._linkify_equation_for_hierarchy(
                    normalized_eq, qty_map
                )
                equation = f"<br><i>({linkified_eq})</i>"

            return f"<b>{name_display}</b>{equation}"

        def add_node_in_subgraph(qualified_name: str, parent_id: str, sg_lines: list):
            """Recursively add a node and its descendants inside a subgraph block."""
            qty = qty_map.get(qualified_name)
            if not qty or qty.alias_target:
                return

            node_id = qualified_name.replace("::", "_").replace("-", "_")
            emitted.add(node_id)
            label = build_label(qualified_name)
            sg_lines.append(f'        {node_id}["{label}"]')
            sg_lines.append(f"        {parent_id} --- {node_id}")

            children = sorted(qty_children.get(qualified_name, []), key=lambda x: x[0])
            for child_qname, _ in children:
                add_node_in_subgraph(child_qname, node_id, sg_lines)

        def add_node(qualified_name: str, parent_id: str = None):
            qty = qty_map.get(qualified_name)
            if not qty:
                return

            # Skip if this is an alias (will be included in target's box)
            if qty.alias_target:
                return

            node_id = qualified_name.replace("::", "_").replace("-", "_")
            emitted.add(node_id)
            label = build_label(qualified_name)
            is_root = parent_id is None

            if qty.is_kind and not is_root:
                # Dotted edge from parent; node definition goes inside the subgraph
                main_lines.append(f"    {parent_id} -.- {node_id}")
                # Build subgraph block for this is_kind subtree
                subgraph_id = f"kind_{node_id}"
                sg_lines = [f'    subgraph {subgraph_id}[" "]']
                sg_lines.append(f'        {node_id}["{label}"]')
                children = sorted(
                    qty_children.get(qualified_name, []), key=lambda x: x[0]
                )
                for child_qname, _ in children:
                    add_node_in_subgraph(child_qname, node_id, sg_lines)
                sg_lines.append("    end")
                subgraph_lines.extend(sg_lines)
            else:
                # Regular node
                main_lines.append(f'    {node_id}["{label}"]')
                if parent_id:
                    main_lines.append(f"    {parent_id} --- {node_id}")
                children = sorted(
                    qty_children.get(qualified_name, []), key=lambda x: x[0]
                )
                for child_qname, child_qty in children:
                    add_node(child_qname, node_id)

        # Start with the root (which should be the qualified root name, or just 'dimensionless')
        if root_name == "dimensionless":
            add_node("dimensionless")
        else:
            # Find the first root with this name
            for qname, qty in qualified_quantities:
                is_root = (
                    hasattr(qty, "parent_from_cpp") and qty.parent_from_cpp == "<root>"
                )
                if qty.name == root_name and is_root:
                    add_node(qname)
                    break

        # A pair declared with `opposite_of` gets one double arrow; descendants inherit it
        opposite_lines: list[str] = []
        for qname, qty in sorted(qty_map.items()):
            if not qty.declared_opposite or qty.alias_target:
                continue
            node_id = qname.replace("::", "_").replace("-", "_")
            opposite_id = qty.declared_opposite.replace("::", "_").replace("-", "_")
            if node_id in emitted and opposite_id in emitted:
                opposite_lines.append(f"    {opposite_id} <-. opposite .-> {node_id}")

        lines = (
            ["```mermaid", "flowchart LR"]
            + main_lines
            + subgraph_lines
            + opposite_lines
            + ["```"]
        )
        result = "\n".join(lines)
        legend: list[str] = []
        # strict-kind subgraphs are present if there is any dotted -.- edge
        if any("-.-" in line for line in main_lines):
            legend.append(
                "- Subgraphs with a dotted line from the parent indicate a distinct quantity kind "
                "(declared with `strict_kind`). "
                "These subtrees are type-isolated: quantities inside cannot be added or compared to those "
                "outside their subgraph without explicit conversion.\n"
            )
        if opposite_lines:
            legend.append(
                "- A double arrow labeled _opposite_ joins two "
                "[opposite quantities]"
                "(../../../users_guide/framework_basics/systems_of_quantities.md#opposite-quantities) "
                "(declared with `opposite_of`). The pair holds for their descendants too, and only "
                "`to_opposite` converts directly between them.\n"
            )
        if legend:
            result += "\n\n**Legend:**\n\n" + "".join(legend)
        elif not result.endswith("\n"):
            result += "\n"
        return result


class CppMetadataExtractor:
    """Extract quantity metadata by compiling and running a C++ program"""

    def __init__(self, parser: SystemsParser, source_dir: Path):
        self.parser = parser
        self.source_dir = source_dir
        self.metadata = (
            {}
        )  # (namespace, qty_name) -> {dimension, kind_of, parent, character}

    # A program printing this many quantities compiles in a few seconds, so
    # larger systems (ISQ) are split to keep the slowest program short.
    QUANTITIES_PER_PROGRAM = 100

    def extract_metadata(self):
        """Compile and run one small program per system, reusing cached results.

        A single program over every system header took most of a regeneration,
        and almost none of that was the quantities: it was parsing headers such
        as the CODATA constants, which define no quantity at all. Each program
        now includes only the headers of the system it prints, the programs
        build in parallel, and each result is cached under a hash of the
        preprocessed source, so a header edit recompiles only the programs that
        can actually see it, and a comment-only edit recompiles none.
        """
        compiler = None
        for candidate in [
            "g++-14",
            "g++-13",
            "g++-12",
            "g++",
            "clang++-18",
            "clang++-17",
            "clang++",
            "c++",
        ]:
            if shutil.which(candidate):
                compiler = candidate
                break

        if not compiler:
            print("Warning: No suitable C++23 compiler found (tried g++, clang++, c++)")
            print("         Quantity metadata extraction skipped")
            return

        flags = [
            "-std=c++23",
            f"-I{self.source_dir}/src/core/include",
            f"-I{self.source_dir}/src/systems/include",
        ]
        version = subprocess.run(
            [compiler, "--version"], capture_output=True, text=True
        ).stdout
        cache_dir = self._metadata_cache_dir()
        cache_dir.mkdir(parents=True, exist_ok=True)
        programs = self._generate_cpp_programs()

        with tempfile.TemporaryDirectory(prefix="systems-reference-") as work:
            with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
                results = list(
                    pool.map(
                        lambda item: self._run_program(
                            *item, compiler, flags, version, cache_dir, Path(work)
                        ),
                        programs.items(),
                    )
                )

        compiled = sum(1 for _, was_compiled in results if was_compiled)
        print(
            f"  ✓ {len(programs)} metadata programs: {compiled} compiled, "
            f"{len(programs) - compiled} cached"
        )
        for output, _ in results:
            if output is not None:
                self._parse_output(output)
        self._prune_metadata_cache(cache_dir)

    @staticmethod
    def _metadata_cache_dir() -> Path:
        # outside the repository, like the MrDocs cache, so `properdocs serve`
        # never watches it and git never sees it
        if platform.system() == "Windows":
            base = os.environ.get("LOCALAPPDATA") or Path.home() / "AppData" / "Local"
        elif platform.system() == "Darwin":
            base = Path.home() / "Library" / "Caches"
        else:
            base = os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache"
        return Path(base) / "mp-units" / "systems_reference"

    @staticmethod
    def _prune_metadata_cache(cache_dir: Path, max_age_days: int = 30):
        # Entries are shared between worktrees, so one unused by this run may be
        # another checkout's. Only those nobody has read for a month go.
        import time

        cutoff = time.time() - max_age_days * 86400
        for entry in cache_dir.glob("*.txt"):
            try:
                if entry.stat().st_mtime < cutoff:
                    entry.unlink()
            except OSError:
                pass

    def _run_program(self, label, code, compiler, flags, version, cache_dir, work):
        """Return (output or None, whether it had to be compiled)."""
        cpp_file = work / f"{label}.cpp"
        cpp_file.write_text(code)

        # The preprocessed text, without line markers, is everything that can
        # change the output, and it is the same in every checkout. Comments are
        # already gone from it, so editing one does not invalidate the cache.
        result = subprocess.run(
            [compiler, *flags, "-E", "-P", str(cpp_file)],
            capture_output=True,
            text=True,
            timeout=300,
        )
        if result.returncode != 0:
            print(f"Warning: Failed to preprocess metadata program {label}:")
            print(result.stderr)
            return None, False
        hasher = hashlib.sha256()
        for part in (compiler, version, *flags[:1], result.stdout):
            hasher.update(part.encode())
            hasher.update(b"\0")
        cached = cache_dir / f"{hasher.hexdigest()}.txt"
        if cached.is_file():
            cached.touch()  # keeps it from being pruned
            return cached.read_text(), False

        exe_file = cpp_file.with_suffix("")
        result = subprocess.run(
            [compiler, *flags, str(cpp_file), "-o", str(exe_file)],
            capture_output=True,
            text=True,
            timeout=300,
        )
        if result.returncode != 0:
            kept = Path(tempfile.gettempdir()) / f"systems_reference_{label}.cpp"
            shutil.copyfile(cpp_file, kept)
            print(
                f"Warning: Failed to compile metadata program {label} with {compiler}:"
            )
            print(result.stderr)
            print(f"         C++ file preserved for inspection: {kept}")
            return None, True

        try:
            result = subprocess.run(
                [str(exe_file)], capture_output=True, text=True, timeout=60
            )
        except subprocess.TimeoutExpired:
            print(f"Warning: Metadata program {label} timed out")
            return None, True
        if result.returncode != 0:
            print(f"Warning: Failed to run metadata program {label}:")
            print(result.stderr)
            return None, True

        # written aside and renamed, so a concurrent run never reads half a file
        partial = cached.with_name(f"{cached.stem}.{os.getpid()}.tmp")
        partial.write_text(result.stdout)
        os.replace(partial, cached)
        return result.stdout, True

    def _include_paths(self, files) -> List[str]:
        roots = [
            self.source_dir / "src" / "core" / "include",
            self.source_dir / "src" / "systems" / "include",
        ]
        paths = []
        for file in files:
            for root in roots:
                if file.is_relative_to(root):
                    paths.append(file.relative_to(root).as_posix())
                    break
        return paths

    def _generate_cpp_programs(self) -> Dict[str, str]:
        """One program per system defining quantities, larger ones split in chunks.

        Each includes only its own system's headers, which also include whatever
        that system builds on. The output is identical to that of a single
        program including every header, and far cheaper to compile.
        """
        calls: Dict[str, List[str]] = defaultdict(list)
        headers: Dict[str, List[str]] = defaultdict(list)

        # dimensionless is a special case, defined in the core library
        calls["core"].append('  print_quantity("", "dimensionless", dimensionless);')
        headers["core"].append("mp-units/core.h")

        for system_key, system in sorted(self.parser.systems.items()):
            for qty in sorted(system.quantities, key=lambda q: q.name):
                if qty.alias_target:  # Skip aliases
                    continue
                if system.namespace:  # Regular namespace
                    calls[system_key].append(
                        f"  PRINT_QTY({system.namespace}, {qty.name});"
                    )
                elif qty.name != "dimensionless":  # Empty namespace (core) = mp_units::
                    calls[system_key].append(
                        f'  print_quantity("", "{qty.name}", {qty.name});'
                    )
            if calls.get(system_key):
                for include in self._include_paths(system.files):
                    if include not in headers[system_key]:
                        headers[system_key].append(include)

        programs = {}
        for system_key, system_calls in calls.items():
            count = -(-len(system_calls) // self.QUANTITIES_PER_PROGRAM)
            size = -(-len(system_calls) // count)
            for index in range(count):
                label = system_key if count == 1 else f"{system_key}_{index}"
                programs[label] = self._generate_cpp_program(
                    headers[system_key],
                    system_calls[index * size : (index + 1) * size],
                )
        return programs

    @staticmethod
    def _generate_cpp_program(headers: List[str], calls: List[str]) -> str:
        """Generate a C++ program that outputs metadata for the given quantities"""
        lines = ["// Auto-generated program to extract quantity metadata"]
        lines.extend(f"#include <{header}>" for header in headers)

        lines.extend(
            [
                "#include <iostream>",
                "",
                "using namespace mp_units;",
                "",
                "constexpr std::string_view get_parent(QuantitySpec auto qs)",
                "{",
                "  if constexpr (requires { qs._parent_; })",
                "    return detail::type_name<std::remove_const_t<decltype(qs._parent_)>>();",
                "  else",
                '    return "<root>";',
                "}",
                "",
                "// the quantity named in this quantity's own `opposite_of`, not one inherited from its parent",
                "template<QuantitySpec QS>",
                "constexpr std::string_view get_declared_opposite(QS)",
                "{",
                "  if constexpr (!requires { QS::_opposite_; })",
                '    return "<none>";',
                "  else if constexpr (requires { QS::_parent_._opposite_; }) {",
                "    if constexpr (std::is_same_v<std::remove_const_t<decltype(QS::_opposite_)>,",
                "                                 std::remove_const_t<decltype(QS::_parent_._opposite_)>>)",
                '      return "<none>";',
                "    else",
                "      return detail::type_name<std::remove_const_t<decltype(QS::_opposite_)>>();",
                "  } else",
                "    return detail::type_name<std::remove_const_t<decltype(QS::_opposite_)>>();",
                "}",
                "",
                "constexpr std::string_view character_to_string(quantity_character ch)",
                "{",
                "  // `quantity_character` has no comparison operators, so read the axes",
                "  const bool is_complex = ch.field == quantity_field::complex;",
                "  switch (ch.order) {",
                "    case quantity_tensor_order::scalar:",
                '      return is_complex ? "complex scalar" : "scalar";',
                "    case quantity_tensor_order::vector:",
                '      return is_complex ? "complex vector" : "vector";',
                "    case quantity_tensor_order::tensor:",
                '      return is_complex ? "complex tensor" : "tensor";',
                "  }",
                '  return "unknown";',
                "}",
                "",
                "template<QuantitySpec QS>",
                "void print_quantity(std::string_view namespace_name, "
                "std::string_view name, QS qs)",
                "{",
                '  std::cout << namespace_name << ","'
                '            << name << ","'
                "            << character_to_string("
                'detail::definite_character<detail::admitted_character(QS{})>()) << ","'
                '            << dimension_symbol(get_dimension(qs)) << ","'
                '            << std::boolalpha << (qs == detail::get_kind_tree_root(qs)) << ","'
                '            << detail::type_name<decltype(get_kind(qs))>() << ","'
                '            << get_parent(qs) << ","'
                "            << detail::type_name<decltype(detail::get_hierarchy_root(qs))>() "
                '            << ","'
                "            << std::boolalpha << is_non_negative(qs)"
                '            << ","'
                "            << get_declared_opposite(qs)"
                '            << "\\n";',
                "}",
                "",
                "#define PRINT_QTY(ns, qty) print_quantity(#ns, #qty, ns::qty)",
                "",
                "int main()",
                "{",
            ]
        )
        lines.extend(calls)
        lines.extend(["  return 0;", "}"])
        return "\n".join(lines)

    def _parse_output(self, output: str):
        """Parse C++ program output and store metadata"""
        for line in output.strip().split("\n"):
            if not line:
                continue

            # Format: namespace,name,character,dimension_symbol,is_kind,
            # kind_of_type,parent_type,hierarchy_root,non_negative,declared_opposite
            parts = line.split(",", 9)
            if len(parts) != 10:
                continue

            (
                namespace,
                name,
                character,
                dim_symbol,
                is_kind_str,
                kind_of,
                parent,
                hierarchy_root,
                non_negative_str,
                declared_opposite,
            ) = parts

            # Parse is_kind and non_negative booleans
            is_kind = is_kind_str.strip().lower() == "true"
            non_negative = non_negative_str.strip().lower() == "true"

            # Condition-parameterized specs (MP_UNITS_PHOTOMETRIC_QSPEC) have type names like
            # `isq::luminous_flux_<mp_units::isq::photopic_vision{}>`; documentation covers their
            # photopic default instantiation, which carries the plain name without the template
            def strip_condition_template(type_str: str) -> str:
                return re.sub(r"(\w+)_<.*", r"\1", type_str)

            # Extract kind_of from: mp_units::kind_of_<mp_units::isq::length>; std::string_view = ...
            # We want: isq::length
            kind_match = kind_of.split("mp_units::kind_of_<mp_units::")
            if len(kind_match) > 1:
                kind_str = strip_condition_template(kind_match[1].split(">")[0])
            else:
                kind_str = ""

            # Extract parent from: mp_units::isq::length; std::string_view = ...
            # We want: isq::length
            if "<root>" in parent:
                parent_str = "<root>"
            else:
                parent_match = parent.split("mp_units::")
                if len(parent_match) > 1:
                    parent_str = strip_condition_template(parent_match[1].split(";")[0])
                else:
                    parent_str = strip_condition_template(parent)

            # Extract hierarchy_root from: mp_units::isq::length; std::string_view = ...
            # We want: isq::length
            hierarchy_root_match = hierarchy_root.split("mp_units::")
            if len(hierarchy_root_match) > 1:
                hierarchy_root_str = strip_condition_template(
                    hierarchy_root_match[1].split(";")[0]
                )
            else:
                hierarchy_root_str = strip_condition_template(hierarchy_root)

            # Extract the declared opposite from: mp_units::isq::altitude
            # We want: isq::altitude
            if "<none>" in declared_opposite:
                declared_opposite_str = ""
            else:
                declared_opposite_str = strip_condition_template(
                    declared_opposite.strip().removeprefix("mp_units::")
                )

            # Handle dimensionless specially
            if not namespace:
                namespace = ""

            # Store metadata
            key = (namespace, name)
            self.metadata[key] = {
                "dimension": dim_symbol,
                "is_kind": is_kind,
                "non_negative": non_negative,
                "kind_of": kind_str,
                "parent": parent_str,
                "hierarchy_root": hierarchy_root_str,
                "character": character,
                "declared_opposite": declared_opposite_str,
            }

    def apply_metadata(self):
        """Apply extracted metadata to quantity objects"""
        for namespace, system in self.parser.systems.items():
            for qty in system.quantities:
                key = (namespace, qty.name)
                if key in self.metadata:
                    meta = self.metadata[key]
                    qty.dimensional_formula = (
                        meta["dimension"] if meta["dimension"] != "1" else "—"
                    )
                    if (
                        qty.dimensional_formula == "—"
                        and namespace == ""
                        and qty.name == "dimensionless"
                    ):
                        qty.dimensional_formula = "1"
                    # Apply all metadata from C++ extraction
                    qty.character = meta["character"]
                    qty.kind_of = meta["kind_of"]
                    qty.parent_from_cpp = meta["parent"]
                    qty.hierarchy_root = meta["hierarchy_root"]
                    # Use the is_kind and non_negative values from C++ (definitive source)
                    qty.is_kind = meta["is_kind"]
                    qty.non_negative = meta["non_negative"]
                    qty.declared_opposite = meta["declared_opposite"]


def main():
    """Main entry point"""
    script_dir = Path(__file__).parent
    project_root = script_dir.parent
    systems_dir = project_root / "src" / "systems" / "include" / "mp-units" / "systems"
    output_dir = project_root / "docs" / "reference" / "systems_reference"
    properdocs_file = project_root / "properdocs.yml"

    if not systems_dir.exists():
        print(f"Error: Systems directory not found: {systems_dir}", file=sys.stderr)
        return 1

    print(f"Parsing systems from: {systems_dir}")
    parser = SystemsParser(systems_dir)
    parser.parse_all_systems()
    parser.populate_secondary_namespaces()

    print(f"Found {len(parser.systems)} systems")
    for ns, system in parser.systems.items():
        base_units = len([u for u in system.units if u.is_base])
        derived_units = len(
            [u for u in system.units if not u.is_base and not u.is_alias]
        )
        point_origins = len(system.point_origins)
        prefixes = len(system.prefixes)
        constants = len(system.constants)
        print(
            f"  - {ns}: {len(system.dimensions)} dims, "
            f"{len(system.quantities)} qtys, {base_units} base units, "
            f"{derived_units} derived units, {point_origins} point origins, "
            f"{prefixes} prefixes, {constants} constants"
        )

    print("\nExtracting metadata from C++...")
    extractor = CppMetadataExtractor(parser, project_root)
    extractor.extract_metadata()
    extractor.apply_metadata()
    print(f"  ✓ Extracted metadata for {len(extractor.metadata)} quantities")

    print(f"\nGenerating documentation to: {output_dir}")
    # Every page is regenerated, because the global ones (the indices, and the
    # namespace suffix a hierarchy page gets when its root name exists in two
    # systems) can change with any system. Only the pages whose content differs
    # are then written, so ProperDocs rebuilds those and leaves the rest alone.
    with tempfile.TemporaryDirectory(prefix="systems-reference-") as staging_dir:
        staging = Path(staging_dir)
        generator = DocumentationGenerator(parser, staging)
        generator.generate_systems_index()
        generator.generate_dimensions_index()
        generator.generate_quantities_index()
        generator.generate_units_index()
        generator.generate_prefixes_index()
        generator.generate_constants_index()
        generator.generate_point_origins_index()
        hierarchy_count = generator.generate_cross_system_hierarchies()
        generator.generate_hierarchies_overview()
        generator.generate_per_system_pages()
        written, removed, kept = sync_generated_pages(staging, output_dir)
    print(f"  ✓ {written} pages written, {removed} removed, {kept} unchanged")

    print("\nUpdating properdocs configuration...")
    generator.update_properdocs_config(properdocs_file)

    total_dims = sum(len(s.dimensions) for s in parser.systems.values())
    total_qtys = sum(len(s.quantities) for s in parser.systems.values())
    total_units = sum(len(s.units) for s in parser.systems.values())
    total_origins = sum(len(s.point_origins) for s in parser.systems.values())
    total_prefixes = sum(len(s.prefixes) for s in parser.systems.values())
    total_constants = sum(len(s.constants) for s in parser.systems.values())

    print("\nDocumentation generation complete!")
    print(f"  - {len(parser.systems)} systems processed")
    print(f"  - {total_dims} dimensions documented")
    print(f"  - {total_qtys} quantities documented")
    print(f"  - {hierarchy_count} quantity hierarchies documented")
    print(f"  - {total_units} units documented")
    print(f"  - {total_origins} point origins documented")
    print(f"  - {total_prefixes} prefixes documented")
    print(f"  - {total_constants} constants documented")

    return 0


def sync_generated_pages(staging: Path, destination: Path) -> tuple[int, int, int]:
    """Copy across only what changed, leaving unchanged pages untouched.

    ProperDocs rebuilds a page when its file changes, so rewriting all of them made
    a one-header edit look like a change to every page. This is the pattern of
    `_sync` in scripts/mrdocs/run.py.
    """
    written = removed = kept = 0
    destination.mkdir(parents=True, exist_ok=True)
    fresh = {path.relative_to(staging) for path in staging.rglob("*") if path.is_file()}
    stale = {
        path.relative_to(destination)
        for path in destination.rglob("*")
        if path.is_file()
    }

    # Written before anything is removed. A `properdocs serve` may be reading this
    # tree, and it collects the file list up front: a page that disappears
    # between the listing and the read crashes the build.
    for relative in sorted(fresh):
        source, target = staging / relative, destination / relative
        if target.is_file() and target.read_bytes() == source.read_bytes():
            kept += 1
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)
        written += 1

    for relative in sorted(stale - fresh):
        # written by the caller once generation has succeeded, so never in staging
        if relative == Path(".cache.json"):
            continue
        (destination / relative).unlink()
        removed += 1

    return written, removed, kept


def compute_source_hash(source_root: Path) -> str:
    """Compute hash of all source files to detect changes"""
    hasher = hashlib.sha256()

    # Hash all header files that could affect generation: the systems headers, plus the
    # framework component holding the core dimensionless units (whichever one that is)
    files = sorted(source_root.glob("src/systems/include/mp-units/systems/**/*.h"))
    core_units_header = find_core_units_header(source_root)
    if core_units_header is not None:
        files.append(core_units_header)

    for file_path in files:
        hasher.update(str(file_path.relative_to(source_root)).encode())
        hasher.update(file_path.read_bytes())

    return hasher.hexdigest()


def should_regenerate(source_root: Path, cache_file: Path) -> tuple[bool, str]:
    """Check if regeneration is needed based on source file changes.

    Returns a tuple of (needs_regeneration, current_hash) so the caller can
    reuse the hash that was computed before processing started, rather than
    re-hashing after processing finishes (which could capture intermediate
    file changes made while the script was running).
    """
    current_hash = compute_source_hash(source_root)

    if not cache_file.exists():
        return True, current_hash

    try:
        with open(cache_file, "r") as f:
            cache_data = json.load(f)
            cached_hash = cache_data.get("source_hash", "")
    except (json.JSONDecodeError, OSError):
        return True, current_hash

    return current_hash != cached_hash, current_hash


def save_cache(cache_file: Path, source_hash: str):
    """Save the given source hash to cache.

    The hash passed in must be the one computed *before* processing started so
    that any files modified while the script was running don't get silently
    marked as up-to-date on the next invocation.
    """
    cache_file.parent.mkdir(parents=True, exist_ok=True)

    with open(cache_file, "w") as f:
        json.dump({"source_hash": source_hash}, f, indent=2)
        f.write("\n")  # Add trailing newline for pre-commit


def generate_if_needed(source_root: Path, force: bool = False) -> int:
    """Generate documentation only if sources changed or forced"""
    cache_file = source_root / "docs/reference/systems_reference/.cache.json"

    # Compute the hash *before* processing so that any files modified while
    # the script is running are not silently treated as already processed.
    needs_regen, pre_run_hash = should_regenerate(source_root, cache_file)

    if not force and not needs_regen:
        print("Systems reference documentation is up to date (sources unchanged)")
        return 0

    print("Generating systems reference documentation...")
    result = main()

    if result == 0:
        save_cache(cache_file, pre_run_hash)

    return result


# ProperDocs hook integration

# Whether this is `properdocs serve`, where `scripts/docs_serve.py` regenerates the reference in the
# background instead, so that a rebuild never waits for it.
_serving = False


def on_startup(*, command, dirty):
    global _serving
    _serving = command == "serve"


def on_pre_build(config, **kwargs):
    """ProperDocs hook: generate systems reference before building docs"""
    # Determine source root from properdocs config
    docs_dir = Path(config["docs_dir"])
    source_root = docs_dir.parent
    if _serving and (docs_dir / "reference/systems_reference/systems").is_dir():
        return None

    return generate_if_needed(source_root, force=False)


if __name__ == "__main__":
    # Support both direct execution and --force flag
    force = "--force" in sys.argv
    source_root = Path(__file__).parent.parent

    sys.exit(generate_if_needed(source_root, force=force))
