<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# energy Hierarchy

**System:** ISQ

```mermaid
flowchart LR
    isq_energy["<b><a href="../../systems/isq/#energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::energy</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> * pow<2>(<a href="../../systems/isq/#length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">length</a>) / pow<2>(<a href="../../systems/isq/#time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">time</a>))</i>"]
    isq_Fermi_energy["<b><a href="../../systems/isq/#Fermi_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Fermi_energy</a></b>"]
    isq_energy --- isq_Fermi_energy
    isq_Hartree_energy["<b><a href="../../systems/isq/#Hartree_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Hartree_energy</a></b><br><i>(pow<2>(<a href="../../systems/isq/#elementary_charge" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">elementary_charge</a>) / (<a href="../../systems/isq/#electric_constant" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">electric_constant</a> * <a href="../../systems/isq/#Bohr_radius" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">Bohr_radius</a>))</i>"]
    isq_energy --- isq_Hartree_energy
    isq_active_energy["<b><a href="../../systems/isq/#active_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::active_energy</a></b><br><i>(<a href="../../systems/isq/#instantaneous_power" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">instantaneous_power</a> * <a href="../../systems/isq/#time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">time</a>)</i>"]
    isq_energy --- isq_active_energy
    isq_average_energy_loss_per_elementary_charge_produced["<b><a href="../../systems/isq/#average_energy_loss_per_elementary_charge_produced" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::average_energy_loss_per_elementary_charge_produced</a></b><br><i>(<a href="../../systems/isq/#kinetic_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">kinetic_energy</a> / <a href="../../systems/isq/#total_ionization" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">total_ionization</a>)</i>"]
    isq_energy --- isq_average_energy_loss_per_elementary_charge_produced
    isq_beta_disintegration_energy["<b><a href="../../systems/isq/#beta_disintegration_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::beta_disintegration_energy</a></b>"]
    isq_energy --- isq_beta_disintegration_energy
    isq_electron_affinity["<b><a href="../../systems/isq/#electron_affinity" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::electron_affinity</a></b>"]
    isq_energy --- isq_electron_affinity
    isq_energy_imparted["<b><a href="../../systems/isq/#energy_imparted" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::energy_imparted</a></b>"]
    isq_energy --- isq_energy_imparted
    isq_mean_energy_imparted["<b><a href="../../systems/isq/#mean_energy_imparted" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mean_energy_imparted</a></b>"]
    isq_energy_imparted --- isq_mean_energy_imparted
    isq_exchange_integral["<b><a href="../../systems/isq/#exchange_integral" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::exchange_integral</a></b>"]
    isq_energy --- isq_exchange_integral
    isq_gap_energy["<b><a href="../../systems/isq/#gap_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::gap_energy</a></b>"]
    isq_energy --- isq_gap_energy
    isq_superconductor_energy_gap["<b><a href="../../systems/isq/#superconductor_energy_gap" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::superconductor_energy_gap</a></b>"]
    isq_gap_energy --- isq_superconductor_energy_gap
    isq_internal_energy["<b><a href="../../systems/isq/#internal_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::internal_energy</a> | <a href="../../systems/isq/#thermodynamic_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::thermodynamic_energy</a></b>"]
    isq_energy --- isq_internal_energy
    isq_Helmholtz_energy["<b><a href="../../systems/isq/#Helmholtz_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Helmholtz_energy</a> | <a href="../../systems/isq/#Helmholtz_function" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Helmholtz_function</a></b>"]
    isq_internal_energy --- isq_Helmholtz_energy
    isq_enthalpy["<b><a href="../../systems/isq/#enthalpy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::enthalpy</a></b>"]
    isq_internal_energy --- isq_enthalpy
    isq_Gibbs_energy["<b><a href="../../systems/isq/#Gibbs_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Gibbs_energy</a> | <a href="../../systems/isq/#Gibbs_function" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Gibbs_function</a></b>"]
    isq_enthalpy --- isq_Gibbs_energy
    isq_heat["<b><a href="../../systems/isq/#heat" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::heat</a> | <a href="../../systems/isq/#amount_of_heat" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::amount_of_heat</a></b>"]
    isq_internal_energy --- isq_heat
    isq_latent_heat["<b><a href="../../systems/isq/#latent_heat" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::latent_heat</a></b>"]
    isq_heat --- isq_latent_heat
    isq_ionization_energy["<b><a href="../../systems/isq/#ionization_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::ionization_energy</a></b>"]
    isq_energy --- isq_ionization_energy
    isq_level_width["<b><a href="../../systems/isq/#level_width" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::level_width</a></b>"]
    isq_energy --- isq_level_width
    isq_mechanical_work["<b><a href="../../systems/isq/#mechanical_work" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mechanical_work</a> | <a href="../../systems/isq/#work" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::work</a></b><br><i>(<a href="../../systems/isq/#force" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">force</a> * <a href="../../systems/isq/#displacement" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">displacement</a>)</i>"]
    isq_energy --- isq_mechanical_work
    isq_mechanical_energy["<b><a href="../../systems/isq/#mechanical_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mechanical_energy</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> * pow<2>(<a href="../../systems/isq/#length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">length</a>) / pow<2>(<a href="../../systems/isq/#time" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">time</a>))</i>"]
    isq_mechanical_work --- isq_mechanical_energy
    isq_kinetic_energy["<b><a href="../../systems/isq/#kinetic_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::kinetic_energy</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> * pow<2>(<a href="../../systems/isq/#speed" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">speed</a>))</i>"]
    isq_mechanical_energy --- isq_kinetic_energy
    isq_alpha_disintegration_energy["<b><a href="../../systems/isq/#alpha_disintegration_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::alpha_disintegration_energy</a></b>"]
    isq_kinetic_energy --- isq_alpha_disintegration_energy
    isq_maximum_beta_particle_energy["<b><a href="../../systems/isq/#maximum_beta_particle_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::maximum_beta_particle_energy</a></b>"]
    isq_kinetic_energy --- isq_maximum_beta_particle_energy
    isq_resonance_energy["<b><a href="../../systems/isq/#resonance_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::resonance_energy</a></b>"]
    isq_kinetic_energy --- isq_resonance_energy
    isq_potential_energy["<b><a href="../../systems/isq/#potential_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::potential_energy</a></b>"]
    isq_mechanical_energy --- isq_potential_energy
    isq_photon_energy["<b><a href="../../systems/isq/#photon_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::photon_energy</a></b>"]
    isq_energy --- isq_photon_energy
    isq_radiant_energy["<b><a href="../../systems/isq/#radiant_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::radiant_energy</a></b>"]
    isq_energy --- isq_radiant_energy
    isq_reaction_energy["<b><a href="../../systems/isq/#reaction_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::reaction_energy</a></b>"]
    isq_energy --- isq_reaction_energy
    isq_rest_energy["<b><a href="../../systems/isq/#rest_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::rest_energy</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> * pow<2>(<a href="../../systems/isq/#speed_of_light_in_vacuum" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">speed_of_light_in_vacuum</a>))</i>"]
    isq_energy --- isq_rest_energy
    isq_signal_energy_per_binary_digit["<b><a href="../../systems/isq/#signal_energy_per_binary_digit" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::signal_energy_per_binary_digit</a></b><br><i>(<a href="../../systems/isq/#carrier_power" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">carrier_power</a> * <a href="../../systems/isq/#period_of_binary_digits" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">period_of_binary_digits</a>)</i>"]
    isq_energy --- isq_signal_energy_per_binary_digit
    isq_sound_energy["<b><a href="../../systems/isq/#sound_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::sound_energy</a></b><br><i>(<a href="../../systems/isq/#sound_energy_density" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">sound_energy_density</a> * <a href="../../systems/isq/#volume" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">volume</a>)</i>"]
    isq_energy --- isq_sound_energy
    isq_work_function["<b><a href="../../systems/isq/#work_function" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::work_function</a></b>"]
    isq_energy --- isq_work_function
```
