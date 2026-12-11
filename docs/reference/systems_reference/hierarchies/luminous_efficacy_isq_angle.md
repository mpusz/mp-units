<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# luminous_efficacy Hierarchy

**System:** ISQ Angle

```mermaid
flowchart LR
    isq_angle_luminous_efficacy["<b><a href="../../systems/isq_angle/#luminous_efficacy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::luminous_efficacy</a></b><br><i>(<a href="../../systems/isq_angle/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a> / isq::power)</i>"]
    isq_angle_luminous_efficacy -.- isq_angle_luminous_efficacy_of_radiation
    isq_angle_luminous_efficacy -.- isq_angle_luminous_efficacy_of_source
    subgraph kind_isq_angle_luminous_efficacy_of_radiation[" "]
        isq_angle_luminous_efficacy_of_radiation["<b><a href="../../systems/isq_angle/#luminous_efficacy_of_radiation" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::luminous_efficacy_of_radiation</a></b><br><i>(<a href="../../systems/isq_angle/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a> / isq::radiant_flux)</i>"]
        isq_angle_maximum_luminous_efficacy["<b><a href="../../systems/isq_angle/#maximum_luminous_efficacy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::maximum_luminous_efficacy</a></b>"]
        isq_angle_luminous_efficacy_of_radiation --- isq_angle_maximum_luminous_efficacy
        isq_angle_spectral_luminous_efficacy["<b><a href="../../systems/isq_angle/#spectral_luminous_efficacy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::spectral_luminous_efficacy</a></b>"]
        isq_angle_luminous_efficacy_of_radiation --- isq_angle_spectral_luminous_efficacy
    end
    subgraph kind_isq_angle_luminous_efficacy_of_source[" "]
        isq_angle_luminous_efficacy_of_source["<b><a href="../../systems/isq_angle/#luminous_efficacy_of_source" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::luminous_efficacy_of_source</a></b>"]
    end
```

**Legend:**

- Subgraphs with a dotted line from the parent indicate a distinct quantity kind (declared with `strict_kind`). These subtrees are type-isolated: quantities inside cannot be added or compared to those outside their subgraph without explicit conversion.
