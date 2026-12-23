<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# magnetic_moment Hierarchy

**System:** ISQ

```mermaid
flowchart LR
    isq_magnetic_moment["<b><a href="../../systems/isq/#magnetic_moment" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::magnetic_moment</a> | <a href="../../systems/isq/#magnetic_area_moment" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::magnetic_area_moment</a></b><br><i>(<a href="../../systems/isq/#electric_current" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">electric_current</a> * <a href="../../systems/isq/#area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">area</a>)</i>"]
    isq_Bohr_magneton["<b><a href="../../systems/isq/#Bohr_magneton" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Bohr_magneton</a></b>"]
    isq_magnetic_moment --- isq_Bohr_magneton
    isq_nuclear_magneton["<b><a href="../../systems/isq/#nuclear_magneton" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::nuclear_magneton</a></b>"]
    isq_magnetic_moment --- isq_nuclear_magneton
```
