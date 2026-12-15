<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# absorbed_dose_rate Hierarchy

**System:** ISQ

```mermaid
flowchart LR
    isq_absorbed_dose_rate["<b><a href="../../systems/isq/#absorbed_dose_rate" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::absorbed_dose_rate</a></b><br><i>(<a href="../../systems/isq/#absorbed_dose" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">absorbed_dose</a> / <a href="../../systems/isq/#time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">time</a>)</i>"]
    isq_kerma_rate["<b><a href="../../systems/isq/#kerma_rate" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::kerma_rate</a></b><br><i>(<a href="../../systems/isq/#kerma" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">kerma</a> / <a href="../../systems/isq/#time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">time</a>)</i>"]
    isq_absorbed_dose_rate --- isq_kerma_rate
```
