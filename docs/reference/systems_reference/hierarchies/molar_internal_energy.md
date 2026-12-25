<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# molar_internal_energy Hierarchy

**System:** ISQ

```mermaid
flowchart LR
    isq_molar_internal_energy["<b><a href="../../systems/isq/#molar_internal_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::molar_internal_energy</a></b><br><i>(<a href="../../systems/isq/#internal_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">internal_energy</a> / <a href="../../systems/isq/#amount_of_substance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">amount_of_substance</a>)</i>"]
    isq_molar_Helmholtz_energy["<b><a href="../../systems/isq/#molar_Helmholtz_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::molar_Helmholtz_energy</a></b><br><i>(<a href="../../systems/isq/#Helmholtz_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">Helmholtz_energy</a> / <a href="../../systems/isq/#amount_of_substance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">amount_of_substance</a>)</i>"]
    isq_molar_internal_energy --- isq_molar_Helmholtz_energy
    isq_molar_enthalpy["<b><a href="../../systems/isq/#molar_enthalpy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::molar_enthalpy</a></b><br><i>(<a href="../../systems/isq/#enthalpy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">enthalpy</a> / <a href="../../systems/isq/#amount_of_substance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">amount_of_substance</a>)</i>"]
    isq_molar_internal_energy --- isq_molar_enthalpy
    isq_molar_Gibbs_energy["<b><a href="../../systems/isq/#molar_Gibbs_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::molar_Gibbs_energy</a></b><br><i>(<a href="../../systems/isq/#Gibbs_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">Gibbs_energy</a> / <a href="../../systems/isq/#amount_of_substance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">amount_of_substance</a>)</i>"]
    isq_molar_enthalpy --- isq_molar_Gibbs_energy
```
