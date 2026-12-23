<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# angular_momentum Hierarchy

**System:** ISQ

```mermaid
flowchart LR
    isq_angular_momentum["<b><a href="../../systems/isq/#angular_momentum" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::angular_momentum</a></b><br><i>(<a href="../../systems/isq/#position_vector" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">position_vector</a> * <a href="../../systems/isq/#momentum" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">momentum</a>)</i>"]
    isq_angular_impulse["<b><a href="../../systems/isq/#angular_impulse" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::angular_impulse</a></b><br><i>(<a href="../../systems/isq/#moment_of_force" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">moment_of_force</a> * <a href="../../systems/isq/#time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">time</a>)</i>"]
    isq_angular_momentum --- isq_angular_impulse
    isq_spin["<b><a href="../../systems/isq/#spin" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::spin</a></b>"]
    isq_angular_momentum --- isq_spin
    isq_total_angular_momentum["<b><a href="../../systems/isq/#total_angular_momentum" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::total_angular_momentum</a></b>"]
    isq_angular_momentum --- isq_total_angular_momentum
```
