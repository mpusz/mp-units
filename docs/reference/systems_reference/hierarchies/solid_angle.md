<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# solid_angle Hierarchy

**Systems:** Angular, ISQ Angle

```mermaid
flowchart LR
    angular_solid_angle["<b><a href="../../systems/angular/#solid_angle" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">angular::solid_angle</a></b><br><i>(pow<2>(<a href="../../systems/angular/#angle" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">angle</a>))</i>"]
    isq_angle_solid_angular_measure["<b><a href="../../systems/isq_angle/#solid_angular_measure" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::solid_angular_measure</a></b><br><i>(pow<2>(cotes_angle_constant) * isq::area / pow<2>(isq::radius))</i>"]
    angular_solid_angle --- isq_angle_solid_angular_measure
```
