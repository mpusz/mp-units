<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# angular_momentum Hierarchy

**System:** ISQ Angle

```mermaid
flowchart LR
    isq_angle_angular_momentum["<b><a href="../../systems/isq_angle/#angular_momentum" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::angular_momentum</a></b><br><i>(isq::position_vector * isq::momentum / <a href="../../systems/isq_angle/#cotes_angle_constant" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">cotes_angle_constant</a>)</i>"]
    isq_angle_angular_impulse["<b><a href="../../systems/isq_angle/#angular_impulse" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::angular_impulse</a></b><br><i>(<a href="../../systems/isq_angle/#moment_of_force" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">moment_of_force</a> * isq::time)</i>"]
    isq_angle_angular_momentum --- isq_angle_angular_impulse
```
