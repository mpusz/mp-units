<!-- This file is auto-generated. Do not edit manually. -->
<!-- Run: python3 scripts/systems_reference.py --force -->

# length Hierarchy

**System:** ISQ

**Dimension:** dim_length

```mermaid
flowchart LR
    isq_length["<b><a href="../../systems/isq/#length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::length</a></b>"]
    isq_altitude["<b><a href="../../systems/isq/#altitude" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::altitude</a></b>"]
    isq_length --- isq_altitude
    isq_height["<b><a href="../../systems/isq/#height" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::height</a></b>"]
    isq_altitude --- isq_height
    isq_depth["<b><a href="../../systems/isq/#depth" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::depth</a></b>"]
    isq_length --- isq_depth
    isq_diffusion_length["<b><a href="../../systems/isq/#diffusion_length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::diffusion_length</a></b><br><i>(pow<1, 2>(<a href="../../systems/isq/#diffusion_area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">diffusion_area</a>))</i>"]
    isq_length --- isq_diffusion_length
    isq_displacement["<b><a href="../../systems/isq/#displacement" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::displacement</a></b>"]
    isq_length --- isq_displacement
    isq_Burgers_vector["<b><a href="../../systems/isq/#Burgers_vector" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Burgers_vector</a></b>"]
    isq_displacement --- isq_Burgers_vector
    isq_atomic_displacement_vector["<b><a href="../../systems/isq/#atomic_displacement_vector" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::atomic_displacement_vector</a></b>"]
    isq_displacement --- isq_atomic_displacement_vector
    isq_lattice_vector["<b><a href="../../systems/isq/#lattice_vector" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::lattice_vector</a></b>"]
    isq_displacement --- isq_lattice_vector
    isq_fundamental_lattice_vector["<b><a href="../../systems/isq/#fundamental_lattice_vector" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::fundamental_lattice_vector</a></b>"]
    isq_lattice_vector --- isq_fundamental_lattice_vector
    isq_position_vector["<b><a href="../../systems/isq/#position_vector" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::position_vector</a></b>"]
    isq_displacement --- isq_position_vector
    isq_particle_position_vector["<b><a href="../../systems/isq/#particle_position_vector" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::particle_position_vector</a></b>"]
    isq_position_vector --- isq_particle_position_vector
    isq_equilibrium_position_vector["<b><a href="../../systems/isq/#equilibrium_position_vector" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::equilibrium_position_vector</a></b>"]
    isq_particle_position_vector --- isq_equilibrium_position_vector
    isq_sound_particle_displacement["<b><a href="../../systems/isq/#sound_particle_displacement" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::sound_particle_displacement</a></b>"]
    isq_displacement --- isq_sound_particle_displacement
    isq_migration_length["<b><a href="../../systems/isq/#migration_length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::migration_length</a></b><br><i>(pow<1, 2>(<a href="../../systems/isq/#migration_area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">migration_area</a>))</i>"]
    isq_length --- isq_migration_length
    isq_path_length["<b><a href="../../systems/isq/#path_length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::path_length</a> | <a href="../../systems/isq/#arc_length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::arc_length</a></b>"]
    isq_length --- isq_path_length
    isq_distance["<b><a href="../../systems/isq/#distance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::distance</a></b>"]
    isq_path_length --- isq_distance
    isq_London_penetration_depth["<b><a href="../../systems/isq/#London_penetration_depth" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::London_penetration_depth</a></b>"]
    isq_distance --- isq_London_penetration_depth
    isq_coherence_length["<b><a href="../../systems/isq/#coherence_length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::coherence_length</a></b>"]
    isq_distance --- isq_coherence_length
    isq_lattice_plane_spacing["<b><a href="../../systems/isq/#lattice_plane_spacing" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::lattice_plane_spacing</a></b>"]
    isq_distance --- isq_lattice_plane_spacing
    isq_mean_free_path["<b><a href="../../systems/isq/#mean_free_path" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mean_free_path</a></b>"]
    isq_distance --- isq_mean_free_path
    isq_mean_free_path_of_electrons["<b><a href="../../systems/isq/#mean_free_path_of_electrons" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mean_free_path_of_electrons</a></b>"]
    isq_mean_free_path --- isq_mean_free_path_of_electrons
    isq_mean_free_path_of_phonons["<b><a href="../../systems/isq/#mean_free_path_of_phonons" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mean_free_path_of_phonons</a></b>"]
    isq_mean_free_path --- isq_mean_free_path_of_phonons
    isq_radial_distance["<b><a href="../../systems/isq/#radial_distance" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::radial_distance</a></b>"]
    isq_distance --- isq_radial_distance
    isq_mean_linear_range["<b><a href="../../systems/isq/#mean_linear_range" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::mean_linear_range</a></b>"]
    isq_path_length --- isq_mean_linear_range
    isq_slowing_down_length["<b><a href="../../systems/isq/#slowing_down_length" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::slowing_down_length</a></b><br><i>(pow<1, 2>(<a href="../../systems/isq/#slowing_down_area" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">slowing_down_area</a>))</i>"]
    isq_length --- isq_slowing_down_length
    isq_wavelength["<b><a href="../../systems/isq/#wavelength" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::wavelength</a></b>"]
    isq_length --- isq_wavelength
    isq_Compton_wavelength["<b><a href="../../systems/isq/#Compton_wavelength" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Compton_wavelength</a></b>"]
    isq_wavelength --- isq_Compton_wavelength
    isq_width["<b><a href="../../systems/isq/#width" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::width</a> | <a href="../../systems/isq/#breadth" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::breadth</a></b>"]
    isq_length --- isq_width
    isq_diameter["<b><a href="../../systems/isq/#diameter" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::diameter</a></b>"]
    isq_width --- isq_diameter
    isq_radius["<b><a href="../../systems/isq/#radius" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::radius</a></b>"]
    isq_width --- isq_radius
    isq_Bohr_radius["<b><a href="../../systems/isq/#Bohr_radius" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Bohr_radius</a></b>"]
    isq_radius --- isq_Bohr_radius
    isq_electron_radius["<b><a href="../../systems/isq/#electron_radius" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::electron_radius</a></b><br><i>(pow<2>(<a href="../../systems/isq/#elementary_charge" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">elementary_charge</a>) / (<a href="../../systems/isq/#electric_constant" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">electric_constant</a> * <a href="../../systems/isq/#rest_energy" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">rest_energy</a>))</i>"]
    isq_radius --- isq_electron_radius
    isq_gyroradius["<b><a href="../../systems/isq/#gyroradius" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::gyroradius</a> | <a href="../../systems/isq/#Larmor_radius" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::Larmor_radius</a></b><br><i>(<a href="../../systems/isq/#mass" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">mass</a> * <a href="../../systems/isq/#speed" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">speed</a> / (<a href="../../systems/isq/#electric_charge" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">electric_charge</a> * <a href="../../systems/isq/#magnetic_flux_density" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">magnetic_flux_density</a>))</i>"]
    isq_radius --- isq_gyroradius
    isq_nuclear_radius["<b><a href="../../systems/isq/#nuclear_radius" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::nuclear_radius</a></b>"]
    isq_radius --- isq_nuclear_radius
    isq_radius_of_curvature["<b><a href="../../systems/isq/#radius_of_curvature" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::radius_of_curvature</a></b>"]
    isq_radius --- isq_radius_of_curvature
    isq_thickness["<b><a href="../../systems/isq/#thickness" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::thickness</a></b>"]
    isq_width --- isq_thickness
    isq_half_value_thickness["<b><a href="../../systems/isq/#half_value_thickness" style="color: var(--md-mermaid-label-fg-color); text-decoration: none;">isq::half_value_thickness</a></b>"]
    isq_thickness --- isq_half_value_thickness
    isq_altitude <-. opposite .-> isq_depth
```

**Legend:**

- A double arrow labeled _opposite_ joins two [opposite quantities](../../../users_guide/framework_basics/systems_of_quantities.md#opposite-quantities) (declared with `opposite_of`). The pair holds for their descendants too, and only `to_opposite` converts directly between them.
