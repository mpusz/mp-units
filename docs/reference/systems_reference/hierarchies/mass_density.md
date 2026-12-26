<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# mass_density Hierarchy

**System:** ISQ

```mermaid
flowchart LR
    isq_mass_density["<b><a href="../../systems/isq/#mass_density" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mass_density</a> | <a href="../../systems/isq/#density" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::density</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> / <a href="../../systems/isq/#volume" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">volume</a>)</i>"]
    isq_mass_density -.- isq_mass_concentration
    isq_mass_density -.- isq_mass_concentration_of_water
    isq_mass_density -.- isq_mass_concentration_of_water_vapour
    subgraph kind_isq_mass_concentration[" "]
        isq_mass_concentration["<b><a href="../../systems/isq/#mass_concentration" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mass_concentration</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> / <a href="../../systems/isq/#volume" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">volume</a>)</i>"]
    end
    subgraph kind_isq_mass_concentration_of_water[" "]
        isq_mass_concentration_of_water["<b><a href="../../systems/isq/#mass_concentration_of_water" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mass_concentration_of_water</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> / <a href="../../systems/isq/#volume" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">volume</a>)</i>"]
    end
    subgraph kind_isq_mass_concentration_of_water_vapour[" "]
        isq_mass_concentration_of_water_vapour["<b><a href="../../systems/isq/#mass_concentration_of_water_vapour" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mass_concentration_of_water_vapour</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> / <a href="../../systems/isq/#volume" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">volume</a>)</i>"]
    end
```

**Legend:**

- Subgraphs with a dotted line from the parent indicate a distinct quantity kind (declared with `strict_kind`). These subtrees are type-isolated: quantities inside cannot be added or compared to those outside their subgraph without explicit conversion.
