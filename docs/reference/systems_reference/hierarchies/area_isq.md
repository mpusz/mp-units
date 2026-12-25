<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# area Hierarchy

**System:** ISQ

```mermaid
flowchart LR
    isq_area["<b><a href="../../systems/isq/#area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::area</a></b><br><i>(pow<2>(<a href="../../systems/isq/#length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">length</a>))</i>"]
    isq_area -.- isq_cross_section
    isq_diffusion_area["<b><a href="../../systems/isq/#diffusion_area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::diffusion_area</a></b>"]
    isq_area --- isq_diffusion_area
    isq_migration_area["<b><a href="../../systems/isq/#migration_area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::migration_area</a></b>"]
    isq_area --- isq_migration_area
    isq_slowing_down_area["<b><a href="../../systems/isq/#slowing_down_area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::slowing_down_area</a></b>"]
    isq_area --- isq_slowing_down_area
    subgraph kind_isq_cross_section[" "]
        isq_cross_section["<b><a href="../../systems/isq/#cross_section" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::cross_section</a></b>"]
        isq_total_cross_section["<b><a href="../../systems/isq/#total_cross_section" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::total_cross_section</a></b>"]
        isq_cross_section --- isq_total_cross_section
    end
```

**Legend:**

- Subgraphs with a dotted line from the parent indicate a distinct quantity kind (declared with `strict_kind`). These subtrees are type-isolated: quantities inside cannot be added or compared to those outside their subgraph without explicit conversion.
