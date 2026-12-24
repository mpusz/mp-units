<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# duration Hierarchy

**System:** ISQ

**Dimension:** dim_time

```mermaid
flowchart LR
    isq_duration["<b><a href="../../systems/isq/#duration" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::duration</a> | <a href="../../systems/isq/#time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::time</a></b>"]
    isq_half_life["<b><a href="../../systems/isq/#half_life" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::half_life</a></b>"]
    isq_duration --- isq_half_life
    isq_mean_duration_of_life["<b><a href="../../systems/isq/#mean_duration_of_life" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mean_duration_of_life</a> | <a href="../../systems/isq/#mean_life_time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mean_life_time</a></b><br><i>(inverse(<a href="../../systems/isq/#decay_constant" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">decay_constant</a>))</i>"]
    isq_duration --- isq_mean_duration_of_life
    isq_period_duration["<b><a href="../../systems/isq/#period_duration" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::period_duration</a> | <a href="../../systems/isq/#period" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::period</a></b>"]
    isq_duration --- isq_period_duration
    isq_period_of_binary_digits["<b><a href="../../systems/isq/#period_of_binary_digits" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::period_of_binary_digits</a> | <a href="../../systems/isq/#bit_period" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::bit_period</a></b><br><i>(inverse(<a href="../../systems/isq/#binary_digit_rate" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">binary_digit_rate</a>))</i>"]
    isq_period_duration --- isq_period_of_binary_digits
    isq_period_of_data_elements["<b><a href="../../systems/isq/#period_of_data_elements" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::period_of_data_elements</a></b><br><i>(inverse(<a href="../../systems/isq/#transfer_rate" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">transfer_rate</a>))</i>"]
    isq_period_duration --- isq_period_of_data_elements
    isq_reverberation_time["<b><a href="../../systems/isq/#reverberation_time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::reverberation_time</a></b>"]
    isq_duration --- isq_reverberation_time
    isq_time_constant["<b><a href="../../systems/isq/#time_constant" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::time_constant</a></b>"]
    isq_duration --- isq_time_constant
    isq_carrier_lifetime["<b><a href="../../systems/isq/#carrier_lifetime" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::carrier_lifetime</a></b>"]
    isq_time_constant --- isq_carrier_lifetime
    isq_reactor_time_constant["<b><a href="../../systems/isq/#reactor_time_constant" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::reactor_time_constant</a></b>"]
    isq_time_constant --- isq_reactor_time_constant
    isq_relaxation_time["<b><a href="../../systems/isq/#relaxation_time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relaxation_time</a></b>"]
    isq_time_constant --- isq_relaxation_time
```
