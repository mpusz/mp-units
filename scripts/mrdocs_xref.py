"""ProperDocs hook for the MrDocs-generated API reference.

MrDocs writes ~5300 Markdown pages under `API_DIR`. Listing them all in `nav`
makes the sidebar unusable and Material renders the whole tree into every page,
so only the namespaces go into `nav` and each symbol page is grafted onto its
namespace for its own render. This hook does three things:

1. **Navigation.** Builds a `nav` subtree of namespaces and splices it in place
   of the committed `API Reference` entry, then, for each symbol page, grafts
   that page onto its namespace under the category heading it is listed beneath
   (Types, Functions, Concepts, ...).
2. **Cross-references.** Resolves `[text][mp_units::symbol]` against the tagfile
   MrDocs writes, so prose links into the reference by name:

       The [`quantity`][mp_units::quantity] class template ...

   Only symbols a page actually references get a definition, so an unresolved
   name stays visible as literal text instead of silently vanishing.
3. **Synopsis highlighting.** Colours keywords and comments in a synopsis. The
   block cannot go through Pygments because MrDocs has already linked the types
   in it, but the keywords are plain text between those links.

Link URLs are not handled here: the `properdocs_url` Handlebars helper in the
generator emits ProperDocs-style directory URLs directly, where the page paths are
known.
"""

from __future__ import annotations

import html
import importlib.util
import posixpath
import re
import xml.etree.ElementTree as ET
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from properdocs.exceptions import PluginError
from properdocs.plugins import get_plugin_logger
from properdocs.structure.nav import Link, Section
from properdocs.utils import get_relative_url

# A warning logged here fails `properdocs build --strict`, and a print would not.
_log = get_plugin_logger("mrdocs")

# Where `mrdocs` writes its output, relative to `docs_dir`.
API_DIR = "reference/api_reference/mrdocs"
TAGFILE = "reference.tag.xml"
# The heading MrDocs gives a namespace page's list of child namespaces. The
# nav nests the child namespaces under it, so that category is a section
# already and must not also be added as a plain link.
NAMESPACES = "Namespaces"

# The hand-written page the `API Reference` entry points at, in preference to
# the generated one (the whole corpus flattened onto a single page).
LANDING = "reference/api_reference/overview.md"

# The committed `nav` entry the generated subtree replaces. It points at the
# landing page, which becomes the subtree's first child, so the committed nav
# still names a real file and `--strict` stays happy without this hook.
REPLACES = LANDING

# A reference-style link whose label looks like a qualified C++ name.
#
# No `:` in either character class, so the only way across a `::` is the group
# and any label has one parse. Letting both match it made the two ways of
# splitting `::` ambiguous, and an unmatched label cost twice as much per
# segment while the engine tried them all.
_REF = re.compile(r"\]\[([A-Za-z_]\w*(?:::[\w~+\-*/%^&|!=<>\[\]()]+)+)\]")

# A category heading on a namespace page, and the member links beneath it. The
# generator emits ProperDocs directory URLs, relative to where the page is *served*.
_HEADING = re.compile(r"^## (.+)$", re.MULTILINE)
_MEMBER_LINK = re.compile(r'href="([^":#?]+/)"')
# An overload set's page, and the "more" link it gives each of its overloads.
_SYNOPSES = "\n## Synopses\n"
_OVERLOAD_LINK = re.compile(r'<span class="small"><a href="([^":#?]+/)">')

# An example from a doc comment. MrDocs emits it as raw HTML, which Pygments
# never sees: highlighting happens while the Markdown is rendered, and by then
# this is already a finished element. Turning it back into a fenced block hands
# it to the same machinery every other code block in the documentation goes
# through, so an example is highlighted, carries a copy button, and is reachable
# by the Compiler Explorer transform in `docs/javascripts/ce_embed.js`.
_DOC_CODE = re.compile(r'(?s)<pre><code class="language-([\w+-]+)">(.*?)</code></pre>')

# A line in an example that tells `scripts/check_doc_snippets.py` how to compile
# it. The reader has no use for it, so it is dropped from every page, by `_fence`
# in the API reference and by `on_page_markdown` everywhere else.
_SNIPPET_MARKER = re.compile(
    r"^[ \t]*//[ \t]*snippet-(?:(?:template|std|id|after|setup):.*|continues[ \t]*)\n?",
    re.M,
)

# A link from a doc comment into the hand-written documentation, written as
# `[text](docs:users_guide/framework_basics/systems_of_units)`. The target is a
# page under `docs/`, whichever section it belongs to: the user's guide, a how-to
# guide, or a tutorial. A doc comment cannot spell the path itself: generated
# pages sit at five different nesting depths, `nest_namespace_pages` moves them,
# and the `legible-names` suffix in a page name is not stable between runs. The
# scheme survives MrDocs untouched, so the hop is computed here, against the page
# that is actually being rendered.
_DOC_LINK = re.compile(r'(?<=href=")docs:([^"#]+)(#[^"]*)?(?=")')

# A synopsis block, and what is worth colouring inside one.
_SYNOPSIS = re.compile(
    r'(?s)(<pre class="mrdocs-synopsis"><code[^>]*>)(.*?)(</code></pre>)'
)
_ANCHOR = re.compile(r"(?s)<a\b.*?</a>")
_COMMENT = re.compile(r"/\*.*?\*/")
_KEYWORD = re.compile(
    r"\b(?:template|class|struct|union|enum|namespace|typename|concept|requires|"
    r"public|protected|private|friend|virtual|override|final|using|typedef|"
    r"auto|const|constexpr|consteval|constinit|static|inline|explicit|mutable|"
    r"volatile|noexcept|operator|return|decltype|sizeof|alignof|this|nullptr|"
    r"true|false|void|bool|char|char8_t|char16_t|char32_t|wchar_t|int|long|"
    r"short|signed|unsigned|float|double)\b"
)


@dataclass
class _Corpus:
    """What the hook learns once per build, from the generated output."""

    docs_dir: Path = Path()
    files: Any = None

    #: fully qualified symbol name -> page path, for prose cross-references
    xrefs: dict[str, str] = field(default_factory=dict)
    #: namespace page uri -> its fully qualified name
    namespaces: dict[str, str] = field(default_factory=dict)
    #: namespace page uri -> its category headings, in page order, with anchors
    categories: dict[str, list[tuple[str, str]]] = field(default_factory=dict)
    #: symbol page uri -> the category heading it is listed under
    category_of: dict[str, str] = field(default_factory=dict)
    #: overload page uri -> the page of the overload set it belongs to
    set_of: dict[str, str] = field(default_factory=dict)
    #: namespace page uri -> the nav section that holds it
    sections: dict[str, Any] = field(default_factory=dict)

    def reset(self, docs_dir: str) -> None:
        self.docs_dir = Path(docs_dir)
        self.xrefs.clear()
        self.namespaces.clear()
        self.categories.clear()
        self.category_of.clear()
        self.set_of.clear()
        self.sections.clear()

    def page_uri(self, base: str) -> str:
        """Where a scope's page lives.

        run.py moves a namespace page inside its own directory, so that
        `navigation.indexes` folds it into its section instead of rendering the
        namespace twice. Everything else stays beside its directory.
        """
        nested = f"{base}/index.md"
        return nested if (self.docs_dir / nested).is_file() else f"{base}.md"

    def section_for(self, src_uri: str):
        """The nav section of the nearest enclosing namespace."""
        directory = posixpath.dirname(src_uri)
        while directory.startswith(API_DIR):
            section = self.sections.get(f"{directory}/index.md")
            if section is not None:
                return section
            directory = posixpath.dirname(directory)
        return None

    def namespace_uri_of(self, section) -> str:
        """The namespace page uri a nav section was indexed under."""
        for uri, candidate in self.sections.items():
            if candidate is section and uri in self.namespaces:
                return uri
        return ""


_corpus = _Corpus()


@dataclass
class _Graft:
    """Nav nodes added for the page currently rendering, undone on the next."""

    section: Any
    nodes: list[Any]
    pages: list[Any] = field(default_factory=list)
    opened: list[Any] = field(default_factory=list)

    def undo(self) -> None:
        for node in self.nodes:
            if node in self.section.children:
                self.section.children.remove(node)
        for page in self.pages:
            page.parent = None


_graft: _Graft | None = None


# --------------------------------------------------------------------------
# Reading the generated output
# --------------------------------------------------------------------------


def _load_tagfile(corpus: _Corpus) -> None:
    """Symbol names and namespaces, from the tagfile MrDocs writes."""
    path = corpus.docs_dir / API_DIR / TAGFILE
    if not path.is_file():
        return
    for compound in ET.parse(path).getroot().iter("compound"):
        name = compound.findtext("name")
        filename = compound.findtext("filename")
        if not name or not filename:
            continue
        if compound.get("kind") == "namespace":
            base = f"{API_DIR}/{filename}"[: -len(".md")]
            uri = corpus.page_uri(base)
            corpus.namespaces[uri] = name
            # A link to a namespace follows its page to where run.py moved it.
            filename = uri[len(API_DIR) + 1 :]
        # First definition wins: MrDocs emits the primary page first.
        corpus.xrefs.setdefault(name, filename)
        # A function that is not overloaded is no compound of its own, only a member of its
        # namespace or class.
        for member in compound.iter("member"):
            member_name = member.findtext("name")
            anchorfile = member.findtext("anchorfile")
            if member_name and anchorfile:
                corpus.xrefs.setdefault(f"{name}::{member_name}", anchorfile)


def _slug(text: str) -> str:
    """The anchor Python-Markdown's `toc` gives a heading."""
    return re.sub(r"[^\w]+", "-", text.strip().lower()).strip("-")


def _load_categories(corpus: _Corpus) -> None:
    """The category each symbol is listed under, from its namespace page.

    MrDocs groups a namespace's members under `## Types`, `## Functions` and so
    on. That grouping is the one the sidebar mirrors, and it is already in the
    generated Markdown, so there is nothing to recompute.
    """
    for uri in corpus.namespaces:
        path = corpus.docs_dir / uri
        if not path.is_file():
            continue
        text = path.read_text(encoding="utf-8")
        # A page at `a/b/index.md` is served from `a/b/`, which is what its
        # relative links resolve against.
        here = posixpath.dirname(uri)
        headings = list(_HEADING.finditer(text))
        corpus.categories[uri] = [
            (h.group(1).strip(), _slug(h.group(1).strip())) for h in headings
        ]
        for index, heading in enumerate(headings):
            end = (
                headings[index + 1].start() if index + 1 < len(headings) else len(text)
            )
            for link in _MEMBER_LINK.finditer(text[heading.start() : end]):
                served = posixpath.normpath(posixpath.join(here, link.group(1)))
                corpus.category_of.setdefault(
                    corpus.page_uri(served), heading.group(1).strip()
                )
    _load_overload_sets(corpus)


def _load_overload_sets(corpus: _Corpus) -> None:
    """The overload set each overload's own page belongs to.

    A namespace page lists an overload set once, linking to the set's page, so
    the pages of the individual overloads appear in no category. Each set page
    links to its overloads, and that is where the hook learns which set an
    overload page belongs to.
    """
    for uri in list(corpus.category_of):
        path = corpus.docs_dir / uri
        if not path.is_file():
            continue
        text = path.read_text(encoding="utf-8")
        if _SYNOPSES not in text:
            continue
        # `a/b/name.md` is served from `a/b/name/`.
        here = uri[: -len(".md")]
        for link in _OVERLOAD_LINK.finditer(text):
            served = posixpath.normpath(posixpath.join(here, link.group(1)))
            corpus.set_of.setdefault(corpus.page_uri(served), uri)


# --------------------------------------------------------------------------
# Building the navigation
# --------------------------------------------------------------------------


def _namespace_tree(corpus: _Corpus) -> list:
    """A `nav` subtree of namespaces, nested by qualified name.

    One level per namespace, its page leading the section. `navigation.indexes`
    folds that page in, so the row is a link to the namespace with a chevron
    beside it, and the page's categories - and the symbol branch grafted on per
    render - nest underneath.

    The child namespaces go under a `Namespaces` section rather than beside the
    categories, because otherwise a namespace is in the sidebar twice: once in
    the category listing it belongs to and once as a sibling of that listing.
    It also makes every category behave alike, each being an anchor into the
    page and the container of its own members.
    """
    tree: dict = {}
    for uri, name in sorted(corpus.namespaces.items(), key=lambda kv: kv[1]):
        node = tree
        entry: dict = {}
        for part in name.split("::"):
            entry = node.setdefault(part, {"page": None, "children": {}})
            node = entry["children"]
        entry["page"] = uri

    def render(node: dict) -> list:
        out = []
        for key in sorted(node, key=str.lower):
            entry = node[key]
            if not entry["page"]:
                continue
            children = render(entry["children"])
            items = [entry["page"]]
            if children:
                items.append({NAMESPACES: children})
            out.append({key: items})
        return out

    subtree = render(tree)
    landing = LANDING if (corpus.docs_dir / LANDING).is_file() else ""
    if not landing and (corpus.docs_dir / API_DIR / "index.md").is_file():
        landing = f"{API_DIR}/index.md"
    if landing:
        subtree.insert(0, {"Overview": landing})
    return subtree


def _splice(nav, subtree) -> bool:
    """Replace the committed API Reference entry in place. True if found."""
    if isinstance(nav, list):
        for index, item in enumerate(nav):
            if isinstance(item, dict) and len(item) == 1:
                ((key, value),) = item.items()
                if value == REPLACES:
                    nav[index] = {key: subtree}
                    return True
            if _splice(item, subtree):
                return True
    elif isinstance(nav, dict):
        return any(_splice(value, subtree) for value in nav.values())
    return False


# --------------------------------------------------------------------------
# Grafting a symbol page onto its namespace
# --------------------------------------------------------------------------


def _page_url(uri: str) -> str:
    """A page's URL relative to the site root, in ProperDocs directory form.

    ProperDocs resolves a nav `Link` URL against the site root and makes it
    page-relative itself, so handing it an already-relative path resolves
    against the wrong base and lands on the site root.
    """
    if posixpath.basename(uri) == "index.md":
        served = posixpath.dirname(uri)
    else:
        served = uri[: -len(".md")] if uri.endswith(".md") else uri
    return f"{served}/" if served else ""


def _relative_to(title: str, scope: str) -> str:
    """A name with its enclosing scope stripped, for a nested sidebar entry."""
    return (
        title[len(scope) + 2 :] if scope and title.startswith(f"{scope}::") else title
    )


def _ancestor_chain(corpus: _Corpus, src_uri: str, ns_uri: str) -> list[str]:
    """Pages from just below the namespace down to `src_uri`."""
    ns_dir = posixpath.dirname(ns_uri)
    if not src_uri.startswith(f"{ns_dir}/"):
        return []
    parts = [part for part in src_uri[len(ns_dir) + 1 :].split("/") if part]
    if parts and parts[-1].endswith(".md"):
        parts[-1] = parts[-1][: -len(".md")]
    if parts and parts[-1] == "index":
        parts.pop()
    return [
        corpus.page_uri(f"{ns_dir}/{'/'.join(parts[:depth])}")
        for depth in range(1, len(parts) + 1)
    ]


def _wrap_in_ancestors(corpus: _Corpus, page, chain: list[str], scope: str):
    """Nest the page inside a section per enclosing symbol.

    `mp_units::quantity::in` then reads as `quantity` -> `in` rather than as a
    single entry beside the namespace's own categories.
    """
    node: Any = page
    touched = [page]
    for ancestor_uri in reversed(chain[:-1]):
        found = corpus.files.get_file_from_path(ancestor_uri) if corpus.files else None
        ancestor = getattr(found, "page", None)
        if ancestor is None:
            continue
        ancestor.title = _relative_to(ancestor.title or "", scope) or ancestor.title
        node.title = _relative_to(getattr(node, "title", "") or "", ancestor.title)
        wrapper = Section(title=ancestor.title, children=[ancestor, node])
        ancestor.parent = wrapper
        node.parent = wrapper
        touched.append(ancestor)
        node = wrapper
    return node, touched


# What may follow the parameter list of a function declaration, which tells it
# apart from a call of the same name inside the return type (`quantity<cbrt(R), Rep>`).
_AFTER_PARAMS = re.compile(r"\s*(?:const\b|noexcept\b|requires\b|->|=|;|$)")


def _short_signature(markdown: str, name: str) -> str:
    """`name(type, ...)` for the first synopsis on an overload's page.

    The overloads of one set share a name, so the sidebar tells them apart by
    their parameters. Each parameter is shortened to the name of its type, as
    `quantity_point` for `quantity_point<R, PO, Rep> const& qp`, which is enough
    to choose by and keeps the entry on one line. Empty if nothing matches.
    """
    synopsis = _SYNOPSIS.search(markdown)
    if not synopsis:
        return ""
    text = html.unescape(re.sub(r"<[^>]+>", "", synopsis.group(2)))
    for match in re.finditer(rf"\b{re.escape(name)}\(", text):
        # a call inside a requires-expression is not the declaration
        if text.count("{", 0, match.start()) != text.count("}", 0, match.start()):
            continue
        depth, params, current = 1, [], ""
        for end in range(match.end(), len(text)):
            char = text[end]
            depth += char in "<([{"
            depth -= char in ">)]}"
            if depth == 0:
                break
            if char == "," and depth == 1:
                params.append(current)
                current = ""
            else:
                current += char
        else:
            continue
        if not _AFTER_PARAMS.match(text, end + 1):
            continue
        params.append(current)
        types = []
        for param in (p.split("=")[0].strip() for p in params):
            if not param:
                continue
            words = [
                w
                for w in re.findall(r"[\w:.]+", re.sub(r"<.*>", "", param))
                if w not in ("const", "volatile")
            ]
            # the last word names the parameter, unless the type is all there is
            types.append(words[-2] if len(words) > 1 else words[0] if words else param)
        return f"{name}({', '.join(types)})"
    return ""


def _nest_in_overload_set(page, set_uri: str):
    """Nest an overload's page under a row for its set that links to the set's page.

    The set's page is the row itself rather than a child of it, so the name is
    not listed twice, and the overload's entry carries its parameters, because
    the overloads of one set would otherwise read alike.
    """
    found = _corpus.files.get_file_from_path(set_uri) if _corpus.files else None
    set_page = getattr(found, "page", None)
    name = (page.title or "").rsplit("::", 1)[-1]
    page.title = _short_signature(page.markdown or "", name) or page.title
    title = (getattr(set_page, "title", None) or name).rsplit("::", 1)[-1]
    index = Link(title=title, url=_page_url(set_uri))
    index.is_index = True
    wrapper = Section(title=title, children=[index, page])
    index.parent = wrapper
    page.parent = wrapper
    return wrapper, [page]


def _category_nodes(corpus: _Corpus, ns_uri: str, active: str, node) -> list:
    """The namespace's whole category list, with `active` holding the page.

    The other categories come from the namespace page's own table of contents,
    which Material renders only while that page is active, so on a symbol page
    they would otherwise disappear.
    """
    headings = corpus.categories.get(ns_uri, [])
    if not headings or not active:
        return [node]

    base = _page_url(ns_uri)
    nodes = []
    for heading, anchor in headings:
        if heading == NAMESPACES:
            continue
        link = Link(title=heading, url=f"{base}#{anchor}")
        if heading != active:
            nodes.append(link)
            continue
        # Without this the category holding the open page is the one row in
        # the sidebar that cannot be clicked: it is a section, and Material
        # renders a section as a single toggle, so clicking the name collapses
        # the branch being read rather than returning to the listing.
        #
        # `navigation.indexes` splits that row in two, a link to the section's
        # index page and a separate chevron that folds it, which is the
        # behaviour wanted here. Material picks the index by looking for a
        # child with a true `is_index`, takes only its `url`, titles the row
        # from the section itself, and drops it from the child list. A link to
        # the category's heading answers all of that, so the category gets an
        # index page's behaviour without a page existing to be its index.
        link.is_index = True
        link.parent = node
        node.children.insert(0, link)
        nodes.append(node)
    return nodes


def _set_active(section, value: bool) -> None:
    """Set a section's active flag without touching its ancestors.

    `Section.active` is a property that assigns to the parent as well, so
    clearing it again would switch off the whole chain above it.
    """
    section._Section__active = value


def _open_namespaces(section) -> list:
    """Let the namespaces list open on a page that is not inside it.

    `navigation.prune` renders an inactive branch as a plain link, and the
    chevron Material draws beside it is decorative, so on a namespace's own
    page the `Namespaces` row could only be followed and not opened. From a
    page inside a child namespace it behaves, because then it is on the
    active path, which is why it starts refusing and later works.
    """
    opened = []
    for child in section.children:
        if getattr(child, "holds_namespaces", False) and not child.active:
            _set_active(child, True)
            opened.append(child)
    return opened


def _insert(section, nodes: list, pages: list) -> _Graft:
    """Add nodes after the section's own page and its child namespaces."""
    position = 0
    for child in section.children:
        if getattr(child, "is_page", False) or getattr(
            child, "holds_namespaces", False
        ):
            position += 1
        else:
            break
    for offset, node in enumerate(nodes):
        node.parent = section
        section.children.insert(position + offset, node)
    return _Graft(section=section, nodes=nodes, pages=pages)


# --------------------------------------------------------------------------
# Rendering
# --------------------------------------------------------------------------


# The reference documents the API a conforming compiler sees, so the workaround
# macros are rendered as the spelling they take on one, the branch of their
# definition in `bits/hacks.h` or `compat_macros.h` that needs no workaround.
_MACRO_FORMS = {
    "MP_UNITS_NTTP_HACK": "{}",
    "MP_UNITS_NONCONST_TYPE": "decltype(auto({}))",
}

# Conditions that stay visible, because they are real variation in the API rather
# than a workaround. `MP_UNITS_HOSTED` guards the `std::` fallbacks in constraints,
# so a freestanding reader who is shown the guarded alternative alone is told an
# unavailable path is available.
_KEPT_CONDITIONS = ("MP_UNITS_HOSTED",)

# Anything of ours still visible after the pass is a macro nobody has decided how
# to render. Renaming one, or using a new one in an expression, lands here.
_PROJECT_MACRO = re.compile(r"\bMP_UNITS_[A-Z0-9_]+")


def _expand(text: str, name: str, form: str) -> str:
    """Replace `NAME(arg)` with `form`, counting parentheses outside HTML tags.

    A synopsis body is already marked up, so an anchor may sit inside the macro
    argument, so the scan skips `<...>` spans and a bracket in a link cannot end
    the argument early.
    """
    needle, out, pos = name + "(", [], 0
    while (start := text.find(needle, pos)) != -1:
        out.append(text[pos:start])
        depth, i = 1, start + len(needle)
        while i < len(text) and depth:
            char = text[i]
            if char == "<":  # an HTML tag, not a template bracket: skip it whole
                end = text.find(">", i)
                i = len(text) if end == -1 else end + 1
                continue
            if char == "(":
                depth += 1
            elif char == ")":
                depth -= 1
            i += 1
        if depth:  # unbalanced, so leave the text alone rather than mangle it
            out.append(text[start:])
            return "".join(out)
        out.append(form.format(text[start + len(needle) : i - 1]))
        pos = i
    out.append(text[pos:])
    return "".join(out)


def _conforming(markup: str) -> str:
    """Spell a synopsis the way a conforming compiler reads it.

    MrDocs builds its model from the preprocessed source, so declaration
    specifiers arrive expanded (`MP_UNITS_CONSTEVAL` prints as `consteval`).
    Constraint expressions and requires-clauses are echoed from the source text
    instead, which carries the compatibility macros and the `#if MP_UNITS_HOSTED`
    guards into the page. The macros are not API, so they are resolved here. The
    `MP_UNITS_HOSTED` guards are kept (see `_KEPT_CONDITIONS`).
    """

    def one(match: re.Match) -> str:
        opening, body, closing = match.groups()
        for name, form in _MACRO_FORMS.items():
            body = _expand(body, name, form)
        return opening + body + closing

    return _SYNOPSIS.sub(one, markup)


def _leaked(markup: str, src_uri: str) -> None:
    """Fail the build on a macro the reference has no spelling for.

    The alternative is shipping a compiler workaround as though it were API,
    which is invisible in review because the page still renders. `_MACRO_FORMS`
    and `_KEPT_CONDITIONS` are the only places that need updating when one is
    added or renamed.
    """
    for match in _SYNOPSIS.finditer(markup):
        found = set(_PROJECT_MACRO.findall(match.group(2))) - set(_KEPT_CONDITIONS)
        if names := sorted(found):
            raise PluginError(
                f"{src_uri}: synopsis still shows {', '.join(names)}. Add the "
                f"spelling a conforming compiler sees to _MACRO_FORMS, or the "
                f"condition to _KEPT_CONDITIONS, in scripts/mrdocs_xref.py."
            )


_DIRECTIVE = re.compile(
    r"(?m)^[ \t]*#[ \t]*(?:if|ifdef|ifndef|elif|else|endif)\b[^\n]*"
)
_OPENING = re.compile(r"[ \t]*#[ \t]*if")
_CLOSING = re.compile(r"[ \t]*#[ \t]*endif\b")


def _balanced(markup: str) -> str:
    """Close a conditional that a synopsis opens and never ends.

    MrDocs copies a requires-clause from the source up to its last token. When
    the clause ends inside a conditional, as an alternative guarded by
    `#if MP_UNITS_HOSTED` does, the `#endif` after that token is left behind
    and the page shows a block that never closes. The lines of the guarded
    alternative are indented and the declaration after the clause is not, so
    the `#endif` goes before the first line that starts in the first column.
    Remove when cppalliance/mrdocs#1386 is fixed.
    """

    def one(match: re.Match) -> str:
        opening, body, closing = match.groups()
        out: list[str] = []
        depth = 0
        for line in body.split("\n"):
            if _OPENING.match(line):
                depth += 1
            elif _CLOSING.match(line):
                depth = max(depth - 1, 0)
            elif depth and line[:1] not in ("", " ", "\t", "#"):
                out.extend(["#endif"] * depth)
                depth = 0
            out.append(line)
        out.extend(["#endif"] * depth)
        return opening + "\n".join(out) + closing

    return _SYNOPSIS.sub(one, markup)


def _highlight(markup: str) -> str:
    """Colour keywords, comments and preprocessor lines in a synopsis, leaving links untouched."""

    def tokens(text: str) -> str:
        text = _KEYWORD.sub(r'<span class="mrdocs-k">\g<0></span>', text)
        return _COMMENT.sub(r'<span class="mrdocs-c">\g<0></span>', text)

    def wrap(text: str) -> str:
        # a directive is coloured as one line, so the `if` in `#if` is not taken for a keyword
        parts = []
        last = 0
        for directive in _DIRECTIVE.finditer(text):
            parts.append(tokens(text[last : directive.start()]))
            parts.append(f'<span class="mrdocs-p">{directive.group(0)}</span>')
            last = directive.end()
        parts.append(tokens(text[last:]))
        return "".join(parts)

    def one(match: re.Match) -> str:
        opening, body, closing = match.groups()
        parts = []
        last = 0
        for anchor in _ANCHOR.finditer(body):
            parts.append(wrap(body[last : anchor.start()]))
            parts.append(anchor.group(0))
            last = anchor.end()
        parts.append(wrap(body[last:]))
        return opening + "".join(parts) + closing

    return _SYNOPSIS.sub(one, markup)


def _fence(markup: str) -> str:
    """Rewrite MrDocs' raw-HTML examples as fenced code blocks."""

    def one(match: re.Match) -> str:
        language, body = match.groups()
        body = html.unescape(body)
        # The marker tells the snippet checker how to compile the example, or
        # that it cannot be compiled at all. It is addressed to the build, not
        # to the reader, so it is dropped on the way to the page.
        body = _SNIPPET_MARKER.sub("", body)
        # MrDocs opens the block with a newline of its own, which `<pre>` keeps
        # and which would otherwise render as a blank first line.
        body = body.strip("\n")
        # A fence has to be longer than the longest backtick run it encloses.
        longest = max((len(run) for run in re.findall(r"`+", body)), default=0)
        fence = "`" * max(3, longest + 1)
        # MrDocs puts the closing tag and whatever follows it on one line, so
        # both fences are surrounded here. A fence only delimits a block when it
        # sits on a line of its own, and gluing the closing one to the next
        # sentence swallows the rest of the page into the listing.
        return f"\n\n{fence}{language}\n{body}\n{fence}\n\n"

    return _DOC_CODE.sub(one, markup)


def _doc_links(markup: str, page, docs_dir: Path) -> str:
    """Resolve `docs:` targets to a URL relative to the page being rendered.

    The link sits in raw HTML that MrDocs emitted, so ProperDocs does not rewrite it
    the way it rewrites a Markdown link: the served URL has to be built here, or
    the `.md` suffix survives into the page and the link is dead.
    """

    def one(match: re.Match) -> str:
        target, anchor = match.group(1), match.group(2) or ""
        if not (docs_dir / f"{target}.md").is_file():
            _log.warning(f"{page.file.src_uri} links to an unknown page '{target}'")
            return match.group(0)
        return get_relative_url(f"{target}/", page.url) + anchor

    return _DOC_LINK.sub(one, markup)


def _definitions(markdown: str, src_uri: str) -> str:
    """Markdown link definitions for the symbols this page references."""
    wanted = {m.group(1) for m in _REF.finditer(markdown)}
    resolved = {name: _corpus.xrefs[name] for name in wanted if name in _corpus.xrefs}
    if not resolved:
        return ""
    here = posixpath.dirname(src_uri)
    return "\n".join(
        f"[{name}]: {posixpath.relpath(posixpath.join(API_DIR, target), here or '.')}"
        for name, target in sorted(resolved.items())
    )


# --------------------------------------------------------------------------
# ProperDocs events
# --------------------------------------------------------------------------


def _generate_api_reference(docs_dir: Path) -> None:
    """Regenerate the MrDocs output, unless nothing it depends on changed.

    Loaded by path rather than imported, because scripts/ is not a package and
    ProperDocs runs a hook from wherever it was launched.

    This has to happen in `on_config` rather than the more natural
    `on_pre_build`: ProperDocs fires `on_config` first, and the tagfile is read
    below.
    """
    run_py = docs_dir.parent / "scripts" / "mrdocs" / "run.py"
    if not run_py.is_file():
        return

    spec = importlib.util.spec_from_file_location("mrdocs_run", run_py)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)

    if module.generate_if_needed() != 0:
        raise SystemExit("mrdocs: generating the API reference failed")


# Whether this is `properdocs serve`, where `scripts/docs_serve.py` regenerates the reference in the
# background instead, so that a rebuild never waits for MrDocs.
_serving = False


def on_startup(*, command, dirty):
    global _serving
    _serving = command == "serve"


def on_config(config, **kwargs):
    _corpus.reset(config["docs_dir"])
    if not (_serving and (_corpus.docs_dir / API_DIR).is_dir()):
        _generate_api_reference(_corpus.docs_dir)
    if not (_corpus.docs_dir / API_DIR).is_dir():
        return config

    _load_tagfile(_corpus)
    _load_categories(_corpus)
    print(
        f"INFO    -  mrdocs: {len(_corpus.xrefs)} symbols, "
        f"{len(_corpus.namespaces)} namespaces"
    )

    if config.get("nav") and not _splice(config["nav"], _namespace_tree(_corpus)):
        print(f"WARNING -  mrdocs: no '{REPLACES}' entry found in nav")
    return config


def on_files(files, config, **kwargs):
    _corpus.files = files
    return files


def on_nav(nav, config, files, **kwargs):
    """Index the namespace sections so symbol pages can be attached to them."""
    _corpus.sections.clear()

    def walk(items):
        for item in items:
            if not getattr(item, "is_section", False):
                continue
            for child in item.children:
                # `navigation.indexes`: the section's own page leads it.
                is_page = getattr(child, "is_page", False)
                if is_page and child.file.src_uri.startswith(API_DIR):
                    _corpus.sections[child.file.src_uri] = item
                    break
            walk(item.children)

    walk(nav.items)

    # The child namespaces are nested under a `Namespaces` section, so that
    # section stands in for the category of the same name. Point it at the
    # heading it replaces: Material takes a section's index from a child with
    # a true `is_index` and leaves that child out of the list, so the row
    # becomes a link to the listing with a chevron that opens the namespaces.
    for uri, section in _corpus.sections.items():
        if uri not in _corpus.namespaces:
            continue
        anchor = next(
            (
                a
                for heading, a in _corpus.categories.get(uri, [])
                if heading == NAMESPACES
            ),
            "",
        )
        for child in section.children:
            if getattr(child, "is_section", False) and child.title == NAMESPACES:
                child.holds_namespaces = True
                if anchor and not any(
                    getattr(item, "is_index", False) for item in child.children
                ):
                    link = Link(title=NAMESPACES, url=f"{_page_url(uri)}#{anchor}")
                    link.is_index = True
                    link.parent = child
                    child.children.insert(0, link)
                break

    return nav


def on_page_context(context, page, config, nav, **kwargs):
    """Give the page its namespace's sidebar, for this render only.

    A page outside `nav` has no parent, so ProperDocs never marks anything active
    and Material renders a bare sidebar. Grafting it on just before its template
    renders fixes that without putting 5300 entries in `nav`; ProperDocs resets
    `active` in a `finally` after each render, and the graft is undone when the
    next page starts.
    """
    global _graft

    if _graft is not None:
        _graft.undo()
        _graft = None

    src_uri = page.file.src_uri
    if not src_uri.startswith(f"{API_DIR}/"):
        return context

    section = _corpus.section_for(src_uri)
    if section is None:
        return context

    # A namespace page: list its own categories. `navigation.indexes` folds this
    # page into its section, and Material renders the integrated table of
    # contents only for a standalone page item, so they would otherwise vanish.
    if src_uri in _corpus.categories:
        base = _page_url(src_uri)
        _graft = _insert(
            section,
            [
                Link(title=heading, url=f"{base}#{anchor}")
                for heading, anchor in _corpus.categories[src_uri]
                if heading != NAMESPACES
            ],
            [],
        )
        _graft.opened = _open_namespaces(section)
        return context

    if page.parent is not None:
        return context

    ns_uri = _corpus.namespace_uri_of(section)
    scope = _corpus.namespaces.get(ns_uri, "")
    page.title = _relative_to(page.title or "", scope) or page.title

    chain = _ancestor_chain(_corpus, src_uri, ns_uri) if ns_uri else []
    set_uri = (
        _corpus.set_of.get(chain[0])
        if chain and chain[0] not in _corpus.category_of
        else None
    )
    if set_uri:
        node, touched = _nest_in_overload_set(page, set_uri)
        chain.insert(0, set_uri)
    else:
        node, touched = _wrap_in_ancestors(_corpus, page, chain, scope)

    category = _corpus.category_of.get(chain[0] if chain else src_uri)
    if category:
        node = Section(title=category, children=[node])
        node.children[0].parent = node

    _graft = _insert(section, _category_nodes(_corpus, ns_uri, category, node), touched)
    _graft.opened = _open_namespaces(section)
    # Re-assert: ProperDocs set this before the page had a parent, so the activation
    # never propagated up the tree.
    page.active = True
    return context


# Material decides "is this branch pruned" and "is it open" from the one
# `active` flag, so a section cannot be both kept and closed. `_open_namespaces`
# sets the flag to keep the row expandable; this takes the open state back off
# the rendered page, leaving the toggle itself untouched so it still opens.


def _collapse(output: str, href: str) -> str:
    """Uncheck the toggle belonging to the row that links to `href`.

    Keyed on the row's own link rather than on its position, because a page
    inside a namespace renders its parent's namespaces row too, and collapsing
    that one would hide the branch the reader is in.

    Matches nothing if Material ever renders this differently, in which case
    the row stays open as it did before.
    """
    pattern = re.compile(
        r"<input(?P<head>[^>]*md-nav__toggle[^>]*?)\s+checked(?P<tail>[^>]*)>"
        r"(?P<gap>(?:(?!<input\b)[\s\S]){0,800}?"
        r'<a href="' + re.escape(href) + r'" class="md-nav__link)'
    )
    return pattern.sub(r"<input\g<head>\g<tail>>\g<gap>", output, count=1)


def on_post_page(output: str, page, config, **kwargs):
    if not (_graft and _graft.opened):
        return output
    for section in _graft.opened:
        index = next(
            (child for child in section.children if getattr(child, "is_index", False)),
            None,
        )
        if index is not None:
            output = _collapse(output, get_relative_url(index.url, page.url))
        # Cleared here rather than when the graft is undone. ProperDocs marks the
        # next page active before calling `on_page_context`, so clearing it
        # there would undo an activation it had just propagated, and a section
        # the reader is actually inside would come out pruned.
        _set_active(section, False)
    _graft.opened = []
    return output


_TITLE_CODE = re.compile(r"(?m)\A# `(.+)`$")
_ENTITY = re.compile(r"&(lt|gt|amp|quot|#39);")
_ENTITY_TEXT = {"lt": "<", "gt": ">", "amp": "&", "quot": '"', "#39": "'"}


def _unescape(text: str) -> str:
    return _ENTITY.sub(lambda m: _ENTITY_TEXT[m.group(1)], text)


def _heading(markdown: str, page) -> str:
    """Spell the angle brackets in a page title as themselves.

    MrDocs escapes the declaration for HTML, so `operator<=>` arrives as
    `operator&lt;=&gt;`. The page heading is a code span (see the
    wrapper layout), and Markdown does not resolve entities inside one, so those
    would reach the reader literally. The nav takes its text from `page.title`,
    which is set from the same escaped front matter, so fix both.
    """
    if page.title:
        page.title = _unescape(page.title)
    return _TITLE_CODE.sub(lambda m: f"# `{_unescape(m.group(1))}`", markdown, count=1)


def on_page_markdown(markdown: str, page, config, files, **kwargs):
    src_uri = page.file.src_uri
    if src_uri.startswith(f"{API_DIR}/"):
        markdown = _conforming(markdown)
        _leaked(markdown, src_uri)
        markdown = _balanced(markdown)
        markdown = _highlight(markdown)
        markdown = _heading(markdown, page)
        markdown = _fence(markdown)
        markdown = _doc_links(markdown, page, Path(config["docs_dir"]))
    else:
        markdown = _SNIPPET_MARKER.sub("", markdown)

    definitions = _definitions(markdown, src_uri)
    return f"{markdown}\n\n{definitions}\n" if definitions else markdown
