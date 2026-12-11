<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# volume_flow_rate Hierarchy

**System:** ISQ

```mermaid
flowchart LR
    isq_volume_flow_rate["<b><a href="../../systems/isq/#volume_flow_rate" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::volume_flow_rate</a></b><br><i>(<a href="../../systems/isq/#velocity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">velocity</a> * <a href="../../systems/isq/#area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">area</a>)</i>"]
    isq_volume_velocity["<b><a href="../../systems/isq/#volume_velocity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::volume_velocity</a></b><br><i>(<a href="../../systems/isq/#sound_particle_velocity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">sound_particle_velocity</a> * <a href="../../systems/isq/#area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">area</a>)</i>"]
    isq_volume_flow_rate --- isq_volume_velocity
```
