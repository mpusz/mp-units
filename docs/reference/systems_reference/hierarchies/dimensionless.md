<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# dimensionless Hierarchy

**Systems:** Core, HEP, ISQ, ISQ Angle, Natural

**Dimension:** dimensionless

```mermaid
flowchart LR
    dimensionless["<b><a href="../../systems/core/#dimensionless" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">dimensionless</a></b>"]
    dimensionless -.- hep_lorentz_factor
    dimensionless -.- hep_phase
    dimensionless -.- hep_relativistic_beta
    isq_Debye_Waller_factor["<b><a href="../../systems/isq/#Debye_Waller_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Debye_Waller_factor</a></b>"]
    dimensionless --- isq_Debye_Waller_factor
    isq_Gruneisen_parameter["<b><a href="../../systems/isq/#Gruneisen_parameter" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Gruneisen_parameter</a></b>"]
    dimensionless --- isq_Gruneisen_parameter
    isq_Hamming_distance["<b><a href="../../systems/isq/#Hamming_distance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Hamming_distance</a></b>"]
    dimensionless --- isq_Hamming_distance
    isq_Poisson_number["<b><a href="../../systems/isq/#Poisson_number" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Poisson_number</a></b><br><i>(<a href="../../systems/isq/#width" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">width</a> / <a href="../../systems/isq/#length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">length</a>)</i>"]
    dimensionless --- isq_Poisson_number
    isq_absorptance["<b><a href="../../systems/isq/#absorptance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::absorptance</a></b><br><i>(<a href="../../systems/isq/#radiant_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiant_flux</a> / <a href="../../systems/isq/#radiant_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiant_flux</a>)</i>"]
    dimensionless --- isq_absorptance
    isq_amount_of_substance_fraction["<b><a href="../../systems/isq/#amount_of_substance_fraction" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::amount_of_substance_fraction</a></b><br><i>(<a href="../../systems/isq/#amount_of_substance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">amount_of_substance</a> / <a href="../../systems/isq/#amount_of_substance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">amount_of_substance</a>)</i>"]
    dimensionless --- isq_amount_of_substance_fraction
    dimensionless -.- isq_angular_measure
    dimensionless -.- isq_atomic_scattering_factor
    isq_binding_fraction["<b><a href="../../systems/isq/#binding_fraction" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::binding_fraction</a></b><br><i>(<a href="../../systems/isq/#relative_mass_defect" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">relative_mass_defect</a> / <a href="../../systems/isq/#nucleon_number" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">nucleon_number</a>)</i>"]
    dimensionless --- isq_binding_fraction
    isq_charge_number["<b><a href="../../systems/isq/#charge_number" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::charge_number</a> | <a href="../../systems/isq/#ionization_number" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::ionization_number</a></b><br><i>(<a href="../../systems/isq/#electric_charge" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">electric_charge</a> / <a href="../../systems/isq/#elementary_charge" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">elementary_charge</a>)</i>"]
    dimensionless --- isq_charge_number
    isq_coupling_factor["<b><a href="../../systems/isq/#coupling_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::coupling_factor</a></b><br><i>(<a href="../../systems/isq/#mutual_inductance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mutual_inductance</a> / pow<1, 2>(pow<2>(<a href="../../systems/isq/#self_inductance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">self_inductance</a>)))</i>"]
    dimensionless --- isq_coupling_factor
    isq_decision_content["<b><a href="../../systems/isq/#decision_content" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::decision_content</a></b>"]
    dimensionless --- isq_decision_content
    isq_drag_coefficient["<b><a href="../../systems/isq/#drag_coefficient" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::drag_coefficient</a> | <a href="../../systems/isq/#drag_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::drag_factor</a></b><br><i>(<a href="../../systems/isq/#drag_force" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">drag_force</a> / (<a href="../../systems/isq/#mass_density" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_density</a> * pow<2>(<a href="../../systems/isq/#speed" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">speed</a>) * <a href="../../systems/isq/#area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">area</a>))</i>"]
    dimensionless --- isq_drag_coefficient
    isq_electric_susceptibility["<b><a href="../../systems/isq/#electric_susceptibility" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::electric_susceptibility</a></b><br><i>(<a href="../../systems/isq/#electric_polarization" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">electric_polarization</a> / <a href="../../systems/isq/#electric_constant" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">electric_constant</a> / <a href="../../systems/isq/#electric_field_strength" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">electric_field_strength</a>)</i>"]
    dimensionless --- isq_electric_susceptibility
    isq_emissivity["<b><a href="../../systems/isq/#emissivity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::emissivity</a></b><br><i>(<a href="../../systems/isq/#radiant_exitance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiant_exitance</a> / <a href="../../systems/isq/#radiant_exitance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiant_exitance</a>)</i>"]
    dimensionless --- isq_emissivity
    isq_spectral_emissivity["<b><a href="../../systems/isq/#spectral_emissivity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::spectral_emissivity</a></b>"]
    isq_emissivity --- isq_spectral_emissivity
    isq_error_probability["<b><a href="../../systems/isq/#error_probability" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::error_probability</a></b>"]
    dimensionless --- isq_error_probability
    isq_fast_fission_factor["<b><a href="../../systems/isq/#fast_fission_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::fast_fission_factor</a></b>"]
    dimensionless --- isq_fast_fission_factor
    isq_internal_conversion_factor["<b><a href="../../systems/isq/#internal_conversion_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::internal_conversion_factor</a></b>"]
    dimensionless --- isq_internal_conversion_factor
    isq_ionizing_radiation_quality_factor["<b><a href="../../systems/isq/#ionizing_radiation_quality_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::ionizing_radiation_quality_factor</a></b>"]
    dimensionless --- isq_ionizing_radiation_quality_factor
    isq_isentropic_exponent["<b><a href="../../systems/isq/#isentropic_exponent" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::isentropic_exponent</a> | <a href="../../systems/isq/#isentropic_expansion_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::isentropic_expansion_factor</a></b><br><i>(<a href="../../systems/isq/#volume" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">volume</a> / <a href="../../systems/isq/#pressure" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">pressure</a> * (<a href="../../systems/isq/#pressure" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">pressure</a> / <a href="../../systems/isq/#volume" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">volume</a>))</i>"]
    dimensionless --- isq_isentropic_exponent
    isq_kinetic_friction_factor["<b><a href="../../systems/isq/#kinetic_friction_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::kinetic_friction_factor</a> | <a href="../../systems/isq/#dynamic_friction_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::dynamic_friction_factor</a></b><br><i>(<a href="../../systems/isq/#kinetic_friction_force" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">kinetic_friction_force</a> / <a href="../../systems/isq/#force" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">force</a>)</i>"]
    dimensionless --- isq_kinetic_friction_factor
    isq_leakage_factor["<b><a href="../../systems/isq/#leakage_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::leakage_factor</a></b><br><i>(pow<2>(<a href="../../systems/isq/#coupling_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">coupling_factor</a>))</i>"]
    dimensionless --- isq_leakage_factor
    isq_logarithmic_decrement["<b><a href="../../systems/isq/#logarithmic_decrement" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::logarithmic_decrement</a></b><br><i>(<a href="../../systems/isq/#damping_coefficient" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">damping_coefficient</a> * <a href="../../systems/isq/#period_duration" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">period_duration</a>)</i>"]
    dimensionless --- isq_logarithmic_decrement
    isq_long_range_order_parameter["<b><a href="../../systems/isq/#long_range_order_parameter" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::long_range_order_parameter</a></b>"]
    dimensionless --- isq_long_range_order_parameter
    isq_loss_factor["<b><a href="../../systems/isq/#loss_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::loss_factor</a></b><br><i>(inverse(<a href="../../systems/isq/#quality_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">quality_factor</a>))</i>"]
    dimensionless --- isq_loss_factor
    isq_loss_probability["<b><a href="../../systems/isq/#loss_probability" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::loss_probability</a></b>"]
    dimensionless --- isq_loss_probability
    isq_luminance_factor["<b><a href="../../systems/isq/#luminance_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::luminance_factor</a></b><br><i>(<a href="../../systems/isq/#luminance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminance</a> / <a href="../../systems/isq/#luminance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminance</a>)</i>"]
    dimensionless --- isq_luminance_factor
    isq_luminous_absorptance["<b><a href="../../systems/isq/#luminous_absorptance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::luminous_absorptance</a></b><br><i>(<a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a> / <a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a>)</i>"]
    dimensionless --- isq_luminous_absorptance
    isq_luminous_efficiency["<b><a href="../../systems/isq/#luminous_efficiency" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::luminous_efficiency</a></b><br><i>(<a href="../../systems/isq/#luminous_efficacy_of_radiation" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_efficacy_of_radiation</a> / <a href="../../systems/isq/#luminous_efficacy_of_radiation" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_efficacy_of_radiation</a>)</i>"]
    dimensionless --- isq_luminous_efficiency
    isq_spectral_luminous_efficiency["<b><a href="../../systems/isq/#spectral_luminous_efficiency" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::spectral_luminous_efficiency</a></b>"]
    isq_luminous_efficiency --- isq_spectral_luminous_efficiency
    isq_luminous_reflectance["<b><a href="../../systems/isq/#luminous_reflectance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::luminous_reflectance</a></b><br><i>(<a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a> / <a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a>)</i>"]
    dimensionless --- isq_luminous_reflectance
    isq_luminous_transmittance["<b><a href="../../systems/isq/#luminous_transmittance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::luminous_transmittance</a></b><br><i>(<a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a> / <a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a>)</i>"]
    dimensionless --- isq_luminous_transmittance
    isq_magnetic_susceptibility["<b><a href="../../systems/isq/#magnetic_susceptibility" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::magnetic_susceptibility</a></b><br><i>(<a href="../../systems/isq/#magnetization" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">magnetization</a> / <a href="../../systems/isq/#magnetic_field_strength" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">magnetic_field_strength</a>)</i>"]
    dimensionless --- isq_magnetic_susceptibility
    isq_mass_fraction["<b><a href="../../systems/isq/#mass_fraction" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mass_fraction</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> / <a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a>)</i>"]
    dimensionless --- isq_mass_fraction
    isq_mass_fraction_of_water["<b><a href="../../systems/isq/#mass_fraction_of_water" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mass_fraction_of_water</a></b><br><i>(<a href="../../systems/isq/#mass_ratio_of_water_to_dry_matter" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_ratio_of_water_to_dry_matter</a> / <a href="../../systems/isq/#mass_ratio_of_water_to_dry_matter" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_ratio_of_water_to_dry_matter</a>)</i>"]
    dimensionless --- isq_mass_fraction_of_water
    isq_mass_fraction_of_dry_matter["<b><a href="../../systems/isq/#mass_fraction_of_dry_matter" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mass_fraction_of_dry_matter</a></b>"]
    isq_mass_fraction_of_water --- isq_mass_fraction_of_dry_matter
    isq_mass_ratio_of_water_to_dry_matter["<b><a href="../../systems/isq/#mass_ratio_of_water_to_dry_matter" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mass_ratio_of_water_to_dry_matter</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> / <a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a>)</i>"]
    dimensionless --- isq_mass_ratio_of_water_to_dry_matter
    isq_mass_ratio_of_water_vapour_to_dry_gas["<b><a href="../../systems/isq/#mass_ratio_of_water_vapour_to_dry_gas" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mass_ratio_of_water_vapour_to_dry_gas</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> / <a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a>)</i>"]
    dimensionless --- isq_mass_ratio_of_water_vapour_to_dry_gas
    isq_maximum_efficiency["<b><a href="../../systems/isq/#maximum_efficiency" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::maximum_efficiency</a></b><br><i>(<a href="../../systems/isq/#thermodynamic_temperature" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">thermodynamic_temperature</a> / <a href="../../systems/isq/#thermodynamic_temperature" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">thermodynamic_temperature</a>)</i>"]
    dimensionless --- isq_maximum_efficiency
    isq_mean_queue_length["<b><a href="../../systems/isq/#mean_queue_length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mean_queue_length</a></b>"]
    dimensionless --- isq_mean_queue_length
    isq_mechanical_efficiency["<b><a href="../../systems/isq/#mechanical_efficiency" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mechanical_efficiency</a></b><br><i>(<a href="../../systems/isq/#mechanical_power" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mechanical_power</a> / <a href="../../systems/isq/#mechanical_power" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mechanical_power</a>)</i>"]
    dimensionless --- isq_mechanical_efficiency
    isq_multiplication_factor["<b><a href="../../systems/isq/#multiplication_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::multiplication_factor</a></b>"]
    dimensionless --- isq_multiplication_factor
    isq_infinite_multiplication_factor["<b><a href="../../systems/isq/#infinite_multiplication_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::infinite_multiplication_factor</a></b>"]
    isq_multiplication_factor --- isq_infinite_multiplication_factor
    isq_neutron_yield_per_absorption["<b><a href="../../systems/isq/#neutron_yield_per_absorption" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::neutron_yield_per_absorption</a></b>"]
    dimensionless --- isq_neutron_yield_per_absorption
    isq_neutron_yield_per_fission["<b><a href="../../systems/isq/#neutron_yield_per_fission" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::neutron_yield_per_fission</a></b>"]
    dimensionless --- isq_neutron_yield_per_fission
    isq_non_leakage_probability["<b><a href="../../systems/isq/#non_leakage_probability" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::non_leakage_probability</a></b>"]
    dimensionless --- isq_non_leakage_probability
    dimensionless -.- isq_number_of_entities
    isq_number_of_turns_in_a_winding["<b><a href="../../systems/isq/#number_of_turns_in_a_winding" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::number_of_turns_in_a_winding</a></b>"]
    dimensionless --- isq_number_of_turns_in_a_winding
    isq_packing_fraction["<b><a href="../../systems/isq/#packing_fraction" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::packing_fraction</a></b><br><i>(<a href="../../systems/isq/#relative_mass_excess" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">relative_mass_excess</a> / <a href="../../systems/isq/#nucleon_number" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">nucleon_number</a>)</i>"]
    dimensionless --- isq_packing_fraction
    isq_power_factor["<b><a href="../../systems/isq/#power_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::power_factor</a></b><br><i>(<a href="../../systems/isq/#active_power" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">active_power</a> / <a href="../../systems/isq/#apparent_power" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">apparent_power</a>)</i>"]
    dimensionless --- isq_power_factor
    isq_quality_factor["<b><a href="../../systems/isq/#quality_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::quality_factor</a></b><br><i>(<a href="../../systems/isq/#reactance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">reactance</a> / <a href="../../systems/isq/#resistance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">resistance</a>)</i>"]
    dimensionless --- isq_quality_factor
    isq_radiance_factor["<b><a href="../../systems/isq/#radiance_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::radiance_factor</a></b><br><i>(<a href="../../systems/isq/#radiance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiance</a> / <a href="../../systems/isq/#radiance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiance</a>)</i>"]
    dimensionless --- isq_radiance_factor
    isq_ratio_of_specific_heat_capacities["<b><a href="../../systems/isq/#ratio_of_specific_heat_capacities" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::ratio_of_specific_heat_capacities</a></b><br><i>(<a href="../../systems/isq/#specific_heat_capacity_at_constant_pressure" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">specific_heat_capacity_at_constant_pressure</a> / <a href="../../systems/isq/#specific_heat_capacity_at_constant_volume" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">specific_heat_capacity_at_constant_volume</a>)</i>"]
    dimensionless --- isq_ratio_of_specific_heat_capacities
    isq_reflectance["<b><a href="../../systems/isq/#reflectance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::reflectance</a></b><br><i>(<a href="../../systems/isq/#radiant_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiant_flux</a> / <a href="../../systems/isq/#radiant_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiant_flux</a>)</i>"]
    dimensionless --- isq_reflectance
    isq_reflectance_factor["<b><a href="../../systems/isq/#reflectance_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::reflectance_factor</a></b><br><i>(<a href="../../systems/isq/#radiant_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiant_flux</a> / <a href="../../systems/isq/#radiant_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiant_flux</a>)</i>"]
    dimensionless --- isq_reflectance_factor
    isq_refractive_index["<b><a href="../../systems/isq/#refractive_index" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::refractive_index</a></b><br><i>(<a href="../../systems/isq/#speed_of_light_in_vacuum" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">speed_of_light_in_vacuum</a> / <a href="../../systems/isq/#speed_of_light_in_a_medium" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">speed_of_light_in_a_medium</a>)</i>"]
    dimensionless --- isq_refractive_index
    isq_relative_humidity["<b><a href="../../systems/isq/#relative_humidity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relative_humidity</a></b><br><i>(<a href="../../systems/isq/#pressure" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">pressure</a> / <a href="../../systems/isq/#pressure" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">pressure</a>)</i>"]
    dimensionless --- isq_relative_humidity
    isq_relative_linear_strain["<b><a href="../../systems/isq/#relative_linear_strain" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relative_linear_strain</a></b><br><i>(<a href="../../systems/isq/#length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">length</a> / <a href="../../systems/isq/#length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">length</a>)</i>"]
    dimensionless --- isq_relative_linear_strain
    isq_relative_mass_concentration_of_vapour["<b><a href="../../systems/isq/#relative_mass_concentration_of_vapour" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relative_mass_concentration_of_vapour</a></b><br><i>(<a href="../../systems/isq/#mass_concentration_of_water_vapour" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_concentration_of_water_vapour</a> / <a href="../../systems/isq/#mass_concentration_of_water_vapour" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_concentration_of_water_vapour</a>)</i>"]
    dimensionless --- isq_relative_mass_concentration_of_vapour
    isq_relative_mass_defect["<b><a href="../../systems/isq/#relative_mass_defect" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relative_mass_defect</a></b><br><i>(<a href="../../systems/isq/#mass_defect" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_defect</a> / <a href="../../systems/isq/#unified_atomic_mass_constant" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">unified_atomic_mass_constant</a>)</i>"]
    dimensionless --- isq_relative_mass_defect
    isq_relative_mass_density["<b><a href="../../systems/isq/#relative_mass_density" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relative_mass_density</a> | <a href="../../systems/isq/#relative_density" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relative_density</a></b><br><i>(<a href="../../systems/isq/#mass_density" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_density</a> / <a href="../../systems/isq/#mass_density" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_density</a>)</i>"]
    dimensionless --- isq_relative_mass_density
    isq_relative_mass_excess["<b><a href="../../systems/isq/#relative_mass_excess" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relative_mass_excess</a></b><br><i>(<a href="../../systems/isq/#mass_excess" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_excess</a> / <a href="../../systems/isq/#unified_atomic_mass_constant" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">unified_atomic_mass_constant</a>)</i>"]
    dimensionless --- isq_relative_mass_excess
    isq_relative_mass_ratio_of_vapour["<b><a href="../../systems/isq/#relative_mass_ratio_of_vapour" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relative_mass_ratio_of_vapour</a></b><br><i>(<a href="../../systems/isq/#mass_ratio_of_water_vapour_to_dry_gas" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_ratio_of_water_vapour_to_dry_gas</a> / <a href="../../systems/isq/#mass_ratio_of_water_vapour_to_dry_gas" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_ratio_of_water_vapour_to_dry_gas</a>)</i>"]
    dimensionless --- isq_relative_mass_ratio_of_vapour
    isq_relative_permeability["<b><a href="../../systems/isq/#relative_permeability" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relative_permeability</a></b><br><i>(<a href="../../systems/isq/#permeability" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">permeability</a> / <a href="../../systems/isq/#magnetic_constant" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">magnetic_constant</a>)</i>"]
    dimensionless --- isq_relative_permeability
    isq_relative_permittivity["<b><a href="../../systems/isq/#relative_permittivity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relative_permittivity</a></b><br><i>(<a href="../../systems/isq/#permittivity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">permittivity</a> / <a href="../../systems/isq/#electric_constant" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">electric_constant</a>)</i>"]
    dimensionless --- isq_relative_permittivity
    isq_relative_volume_strain["<b><a href="../../systems/isq/#relative_volume_strain" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::relative_volume_strain</a></b><br><i>(<a href="../../systems/isq/#volume" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">volume</a> / <a href="../../systems/isq/#volume" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">volume</a>)</i>"]
    dimensionless --- isq_relative_volume_strain
    isq_resonance_escape_probability["<b><a href="../../systems/isq/#resonance_escape_probability" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::resonance_escape_probability</a></b>"]
    dimensionless --- isq_resonance_escape_probability
    isq_rolling_resistance_factor["<b><a href="../../systems/isq/#rolling_resistance_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::rolling_resistance_factor</a></b><br><i>(<a href="../../systems/isq/#force" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">force</a> / <a href="../../systems/isq/#force" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">force</a>)</i>"]
    dimensionless --- isq_rolling_resistance_factor
    isq_rotation["<b><a href="../../systems/isq/#rotation" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::rotation</a></b>"]
    dimensionless --- isq_rotation
    isq_shear_strain["<b><a href="../../systems/isq/#shear_strain" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::shear_strain</a></b><br><i>(<a href="../../systems/isq/#displacement" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">displacement</a> / <a href="../../systems/isq/#thickness" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">thickness</a>)</i>"]
    dimensionless --- isq_shear_strain
    isq_short_range_order_parameter["<b><a href="../../systems/isq/#short_range_order_parameter" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::short_range_order_parameter</a></b>"]
    dimensionless --- isq_short_range_order_parameter
    dimensionless -.- isq_solid_angular_measure
    isq_static_friction_coefficient["<b><a href="../../systems/isq/#static_friction_coefficient" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::static_friction_coefficient</a> | <a href="../../systems/isq/#coefficient_of_static_friction" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::coefficient_of_static_friction</a> | <a href="../../systems/isq/#static_friction_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::static_friction_factor</a></b><br><i>(<a href="../../systems/isq/#static_friction_force" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">static_friction_force</a> / <a href="../../systems/isq/#force" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">force</a>)</i>"]
    dimensionless --- isq_static_friction_coefficient
    dimensionless -.- isq_storage_capacity
    isq_strain["<b><a href="../../systems/isq/#strain" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::strain</a></b>"]
    dimensionless --- isq_strain
    isq_thermal_utilization_factor["<b><a href="../../systems/isq/#thermal_utilization_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::thermal_utilization_factor</a></b>"]
    dimensionless --- isq_thermal_utilization_factor
    isq_thermodynamic_Gruneisen_parameter["<b><a href="../../systems/isq/#thermodynamic_Gruneisen_parameter" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::thermodynamic_Gruneisen_parameter</a></b><br><i>(<a href="../../systems/isq/#cubic_expansion_coefficient" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">cubic_expansion_coefficient</a> /
                (<a href="../../systems/isq/#isothermal_compressibility" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isothermal_compressibility</a> * <a href="../../systems/isq/#specific_heat_capacity_at_constant_volume" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">specific_heat_capacity_at_constant_volume</a> * <a href="../../systems/isq/#mass_density" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass_density</a>))</i>"]
    dimensionless --- isq_thermodynamic_Gruneisen_parameter
    isq_thermodynamic_efficiency["<b><a href="../../systems/isq/#thermodynamic_efficiency" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::thermodynamic_efficiency</a></b><br><i>(<a href="../../systems/isq/#work" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">work</a> / <a href="../../systems/isq/#heat" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">heat</a>)</i>"]
    dimensionless --- isq_thermodynamic_efficiency
    isq_total_ionization["<b><a href="../../systems/isq/#total_ionization" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::total_ionization</a></b><br><i>(<a href="../../systems/isq/#electric_charge" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">electric_charge</a> / <a href="../../systems/isq/#elementary_charge" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">elementary_charge</a>)</i>"]
    dimensionless --- isq_total_ionization
    isq_transmittance["<b><a href="../../systems/isq/#transmittance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::transmittance</a></b><br><i>(<a href="../../systems/isq/#radiant_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiant_flux</a> / <a href="../../systems/isq/#radiant_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiant_flux</a>)</i>"]
    dimensionless --- isq_transmittance
    isq_waiting_probability["<b><a href="../../systems/isq/#waiting_probability" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::waiting_probability</a></b>"]
    dimensionless --- isq_waiting_probability
    isq_angle_luminous_absorptance["<b><a href="../../systems/isq_angle/#luminous_absorptance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::luminous_absorptance</a></b><br><i>(<a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a> / <a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a>)</i>"]
    dimensionless --- isq_angle_luminous_absorptance
    isq_angle_luminous_efficiency["<b><a href="../../systems/isq_angle/#luminous_efficiency" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::luminous_efficiency</a></b><br><i>(<a href="../../systems/isq/#luminous_efficacy_of_radiation" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_efficacy_of_radiation</a> / <a href="../../systems/isq/#luminous_efficacy_of_radiation" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_efficacy_of_radiation</a>)</i>"]
    dimensionless --- isq_angle_luminous_efficiency
    isq_angle_spectral_luminous_efficiency["<b><a href="../../systems/isq_angle/#spectral_luminous_efficiency" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::spectral_luminous_efficiency</a></b>"]
    isq_angle_luminous_efficiency --- isq_angle_spectral_luminous_efficiency
    isq_angle_luminous_reflectance["<b><a href="../../systems/isq_angle/#luminous_reflectance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::luminous_reflectance</a></b><br><i>(<a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a> / <a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a>)</i>"]
    dimensionless --- isq_angle_luminous_reflectance
    isq_angle_luminous_transmittance["<b><a href="../../systems/isq_angle/#luminous_transmittance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::luminous_transmittance</a></b><br><i>(<a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a> / <a href="../../systems/isq/#luminous_flux" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">luminous_flux</a>)</i>"]
    dimensionless --- isq_angle_luminous_transmittance
    isq_angle_radiance_factor["<b><a href="../../systems/isq_angle/#radiance_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq_angle::radiance_factor</a></b><br><i>(<a href="../../systems/isq/#radiance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiance</a> / <a href="../../systems/isq/#radiance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiance</a>)</i>"]
    dimensionless --- isq_angle_radiance_factor
    dimensionless -.- natural_angular_measure
    natural_speed["<b><a href="../../systems/natural/#speed" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">natural::speed</a></b><br><i>(<a href="../../systems/isq/#length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">length</a> / <a href="../../systems/isq/#duration" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">duration</a>)</i>"]
    dimensionless --- natural_speed
    natural_velocity["<b><a href="../../systems/natural/#velocity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">natural::velocity</a></b>"]
    natural_speed --- natural_velocity
    subgraph kind_hep_lorentz_factor[" "]
        hep_lorentz_factor["<b><a href="../../systems/hep/#lorentz_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">hep::lorentz_factor</a></b><br><i>(<a href="../../systems/hep/#coordinate_time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">coordinate_time</a> / <a href="../../systems/hep/#proper_time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">proper_time</a>)</i>"]
    end
    subgraph kind_hep_phase[" "]
        hep_phase["<b><a href="../../systems/hep/#phase" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">hep::phase</a></b>"]
    end
    subgraph kind_hep_relativistic_beta[" "]
        hep_relativistic_beta["<b><a href="../../systems/hep/#relativistic_beta" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">hep::relativistic_beta</a></b>"]
    end
    subgraph kind_isq_angular_measure[" "]
        isq_angular_measure["<b><a href="../../systems/isq/#angular_measure" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::angular_measure</a></b><br><i>(<a href="../../systems/isq/#arc_length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">arc_length</a> / <a href="../../systems/isq/#radius" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radius</a>)</i>"]
        isq_Bragg_angle["<b><a href="../../systems/isq/#Bragg_angle" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Bragg_angle</a></b>"]
        isq_angular_measure --- isq_Bragg_angle
        isq_loss_angle["<b><a href="../../systems/isq/#loss_angle" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::loss_angle</a></b>"]
        isq_angular_measure --- isq_loss_angle
        isq_phase_angle["<b><a href="../../systems/isq/#phase_angle" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::phase_angle</a></b>"]
        isq_angular_measure --- isq_phase_angle
        isq_phase_difference["<b><a href="../../systems/isq/#phase_difference" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::phase_difference</a></b>"]
        isq_phase_angle --- isq_phase_difference
        isq_rotational_displacement["<b><a href="../../systems/isq/#rotational_displacement" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::rotational_displacement</a> | <a href="../../systems/isq/#angular_displacement" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::angular_displacement</a></b><br><i>(<a href="../../systems/isq/#path_length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">path_length</a> / <a href="../../systems/isq/#radius" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radius</a>)</i>"]
        isq_angular_measure --- isq_rotational_displacement
    end
    subgraph kind_isq_atomic_scattering_factor[" "]
        isq_atomic_scattering_factor["<b><a href="../../systems/isq/#atomic_scattering_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::atomic_scattering_factor</a></b>"]
        isq_structure_factor["<b><a href="../../systems/isq/#structure_factor" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::structure_factor</a></b>"]
        isq_atomic_scattering_factor --- isq_structure_factor
    end
    subgraph kind_isq_number_of_entities[" "]
        isq_number_of_entities["<b><a href="../../systems/isq/#number_of_entities" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::number_of_entities</a></b>"]
        isq_nucleon_number["<b><a href="../../systems/isq/#nucleon_number" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::nucleon_number</a> | <a href="../../systems/isq/#mass_number" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mass_number</a></b>"]
        isq_number_of_entities --- isq_nucleon_number
        isq_atomic_number["<b><a href="../../systems/isq/#atomic_number" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::atomic_number</a> | <a href="../../systems/isq/#proton_number" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::proton_number</a></b>"]
        isq_nucleon_number --- isq_atomic_number
        isq_neutron_number["<b><a href="../../systems/isq/#neutron_number" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::neutron_number</a></b>"]
        isq_nucleon_number --- isq_neutron_number
        isq_number_of_states["<b><a href="../../systems/isq/#number_of_states" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::number_of_states</a></b>"]
        isq_number_of_entities --- isq_number_of_states
        isq_number_of_vibrational_modes["<b><a href="../../systems/isq/#number_of_vibrational_modes" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::number_of_vibrational_modes</a></b>"]
        isq_number_of_entities --- isq_number_of_vibrational_modes
        isq_photon_number["<b><a href="../../systems/isq/#photon_number" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::photon_number</a></b><br><i>(<a href="../../systems/isq/#radiant_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radiant_energy</a> / <a href="../../systems/isq/#photon_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">photon_energy</a>)</i>"]
        isq_number_of_entities --- isq_photon_number
    end
    subgraph kind_isq_solid_angular_measure[" "]
        isq_solid_angular_measure["<b><a href="../../systems/isq/#solid_angular_measure" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::solid_angular_measure</a></b><br><i>(<a href="../../systems/isq/#area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">area</a> / pow<2>(<a href="../../systems/isq/#radius" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">radius</a>))</i>"]
    end
    subgraph kind_isq_storage_capacity[" "]
        isq_storage_capacity["<b><a href="../../systems/isq/#storage_capacity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::storage_capacity</a> | <a href="../../systems/isq/#storage_size" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::storage_size</a></b>"]
        isq_equivalent_binary_storage_capacity["<b><a href="../../systems/isq/#equivalent_binary_storage_capacity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::equivalent_binary_storage_capacity</a></b>"]
        isq_storage_capacity --- isq_equivalent_binary_storage_capacity
    end
    subgraph kind_natural_angular_measure[" "]
        natural_angular_measure["<b><a href="../../systems/natural/#angular_measure" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">natural::angular_measure</a></b>"]
    end
```

**Legend:**

- Subgraphs with a dotted line from the parent indicate a distinct quantity kind (declared with `strict_kind`). These subtrees are type-isolated: quantities inside cannot be added or compared to those outside their subgraph without explicit conversion.
