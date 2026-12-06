---
tags:
- Level - Advanced
- System - ISQ
- System - SI
- System - Yard-Pound
- Feature - Affine Space
- Feature - Multi-System Units
- Feature - Runtime Conversion Functions
- Feature - Text Formatting
- Domain - Aerospace
- Domain - Aviation
- Domain - Embedded Systems
---

# UAV: Multiple Altitude Reference Systems

[Try it live on Compiler Explorer](godbolt){ .md-button }

<!-- markdownlint-disable MD013 -->
**Library:**

- [`include/geographic.h`](https://github.com/mpusz/mp-units/blob/master/example/include/geographic.h) - Geographic primitives: 6 bounded angle types (_latitude_, _longitude_, _elevation_, _azimuth_, _bearing_, _heading_) with distinct point origins, overflow policies, and `subkind` type safety

**Example:**

- [`unmanned_aerial_vehicle.cpp`](https://github.com/mpusz/mp-units/blob/master/example/unmanned_aerial_vehicle.cpp) - UAV altitude reference systems
<!-- markdownlint-enable MD013 -->

This advanced example demonstrates a critical challenge in aviation software: managing
multiple _altitude_ reference systems simultaneously. In aviation, _altitudes_ can be measured
relative to different reference points (mean sea level, ground, ellipsoid, launch point),
and confusing these can have catastrophic consequences. **mp-units** makes these distinctions
type-safe and impossible to mix up.

## The Problem: Multiple Altitude Datums

In aviation and UAV operations, _altitude_ can be expressed relative to several different
reference points:

- **MSL** (Mean Sea Level) - _orthometric height above the geoid_
- **AGL** (Above Ground Level) - _height above local terrain_
- **HAE** (Height Above Ellipsoid) - _GPS altitude relative to WGS84 ellipsoid_
- **HAL** (Height Above Launch) - _relative altitude from takeoff point_

Each serves a different purpose, and **mixing them is dangerous**. For example:

- ATC (Air Traffic Control) uses MSL for separation
- Obstacle clearance requires AGL
- GPS provides HAE
- UAVs often track HAL for relative navigation

*[UAV]: Unmanned Aerial Vehicle
*[MSL]: Mean Sea Level
*[AGL]: Above Ground Level
*[HAE]: Height Above Ellipsoid
*[HAL]: Height Above Launch

## Type-Safe Altitude References

### Mean Sea Level (MSL)

The example uses MSL altitude from the `geographic` module as the base reference:

```cpp title="geographic.h" linenums="46"
--8<-- "example/include/geographic.h:46:56"
```

This defines the mean sea level (geoid) reference of orthometric heights, with custom
formatting that appends "AMSL" (Above Mean Sea Level) to clearly identify the reference system.

!!! note "Geographic Coordinate Types"

    The `geographic` module provides **6 distinct angle types**, each with `subkind` to prevent
    accidental mixing:

    - **Coordinates**: _latitude_ (reflects ±90°), _longitude_ (wraps [-180°, 180°)), _elevation_ (reflects ±90°)
    - **Orientation**: _azimuth_ (0° = East, CCW), _bearing_ (0° = North, CW), _heading_ (0° = North, CCW)

    All use half-open intervals `[min, max)` for wrapping (max wraps to min). The `subkind` marker
    prevents operations like `latitude + longitude` or `bearing + heading` at compile time.
    For trigonometric functions, explicit conversion to `angular_measure` is required:

    ```cpp
    // snippet-after: example/unmanned_aerial_vehicle.cpp
    // snippet-setup: const geographic::latitude<double> lat = 54.24772_N;
    const quantity lat_angle = isq::angular_measure(lat.delta_from(geographic::equator));
    si::sin(lat_angle);  // OK - explicitly converted
    ```

    See [`geographic.h`](https://github.com/mpusz/mp-units/blob/master/example/include/geographic.h)
    for complete implementation details.

### Multiple Earth Gravity Models

_HAE altitudes_ depend on which Earth gravity model is used. The example defines an enum for
different Earth gravity models and a templated point origin:

```cpp title="unmanned_aerial_vehicle.cpp" linenums="47"
--8<-- "example/unmanned_aerial_vehicle.cpp:47:57"
```

The template parameter ensures that _HAE altitudes_ using different models are distinct
types that cannot be accidentally mixed. Each combination of _altitude_ reference and
gravity model creates a unique type, making it impossible to accidentally mix them.

### Height Above Launch

For UAVs, tracking _altitude_ relative to the launch point is critical:

```cpp title="unmanned_aerial_vehicle.cpp" linenums="120"
--8<-- "example/unmanned_aerial_vehicle.cpp:120:124"
```

This creates a completely separate _altitude_ reference system for UAV operations,
with its own absolute point origin distinct from MSL, HAE, or any other reference.

## Converting Between Reference Systems

The type system prevents accidental conversions, but allows intentional ones:

### MSL to HAE Conversion

Converting from MSL to HAE requires accounting for the geoid undulation (the difference between
the ellipsoid and mean sea level at a specific location):

```cpp title="unmanned_aerial_vehicle.cpp" linenums="107"
--8<-- "example/unmanned_aerial_vehicle.cpp:107:115"
```

This conversion:

- Requires _geographic position_ (latitude/longitude)
- Accounts for local geoid undulation
- Returns _altitude_ of the correct HAE type for the specified Earth model

### Relative Altitude Calculations

The UAV class demonstrates safe relative _altitude_ tracking:

```cpp title="unmanned_aerial_vehicle.cpp" linenums="145"
--8<-- "example/unmanned_aerial_vehicle.cpp:145:156"
```

The `delta_from()` method safely computes the difference between two points in the same
reference system, returning an _altitude_ difference (a `quantity` of `isq::altitude`).

## Custom Formatting for Each System

Each _altitude_ reference system has custom formatting to make output unambiguous:

```cpp title="unmanned_aerial_vehicle.cpp" linenums="126"
--8<-- "example/unmanned_aerial_vehicle.cpp:126:140"
```

Output clearly shows which reference system is being used:

```text
hal = 1219.20 m HAL
agl = 2925.00 m
EPPR: 54.24772° N 18.6745° E, 4.88 m AMSL, 34.37 m HAE(EGM2008-1)
```

## Practical UAV Operations

The example shows realistic UAV scenarios:

```cpp title="unmanned_aerial_vehicle.cpp" linenums="159"
--8<-- "example/unmanned_aerial_vehicle.cpp:159:181"
```

Each _altitude_ is:

- **Type-safe** - Cannot be accidentally mixed
- **Self-documenting** - The type tells you which reference system
- **Correctly formatted** - Output makes the reference system explicit
- **Efficiently stored** - Zero runtime overhead for the type safety

## Real-World Safety Impact

In actual UAV operations, _altitude_ confusion can cause:

- **Crashes** - Flying into terrain thinking you're higher than you are
- **Airspace violations** - Using wrong _altitude_ reference for clearances
- **Loss of aircraft** - GPS (HAE) vs MSL confusion
- **Regulatory violations** - Incorrect _altitude_ reporting

**mp-units** makes these errors **impossible at compile-time**:

```cpp
// snippet-after: example/unmanned_aerial_vehicle.cpp
msl_altitude msl = mean_sea_level + 1000 * m;
hal_altitude hal = height_above_launch + 500 * m;

// auto sum = msl + hal;              // ❌
// auto diff = msl - hal;             // ❌
// if (msl < hal) { /* ... */ }       // ❌
```

The compiler prevents all accidental mixing of _altitude_ references.

## Key Features Demonstrated

### 1. Multiple Absolute Point Origins

Different origins create incompatible types, preventing dangerous mistakes:

- `mean_sea_level` (MSL)
- `height_above_ellipsoid<Model>` (HAE, templated by gravity model)
- `height_above_launch` (HAL)

### 2. Template Parameters for Configuration

```cpp
--8<-- "example/unmanned_aerial_vehicle.cpp:47:54"
```

The Earth model becomes part of the type, ensuring that HAE _altitudes_ using different models
cannot be confused.

### 3. Safe Relative Calculations

```cpp
// snippet-after: example/unmanned_aerial_vehicle.cpp:decls
// snippet-setup: msl_altitude current_ = mean_sea_level + 120 * si::metre;
// snippet-setup: msl_altitude launch_ = mean_sea_level + 100 * si::metre;
quantity<isq::altitude[m]> climb = current_.delta_from(launch_);
```

The `delta_from()` method safely computes relative _altitudes_ between points in the same
reference system.

### 4. Custom Formatting Per Reference

Each _altitude_ type has specialized formatting showing its reference system,
making output unambiguous and safe to interpret.

### 5. Integration with Geographic Systems

The example integrates with geographic coordinates and Earth models. The geoid undulation
calculation is simplified (using a stub function that returns a constant value), but in
production code this would call a proper geodetic library like
[GeographicLib](https://geographiclib.sourceforge.io/).

## Key Takeaways

- Multiple _altitude_ references are a critical safety issue in aviation
- **mp-units** makes mixing different references a compile error
- Type safety extends to template parameters (gravity models)
- Zero runtime overhead for this additional safety
- Custom formatting prevents interpretation errors
- The type system documents which reference is being used
- Integration with geographic libraries is seamless

For UAV and aviation software, this level of compile-time safety is invaluable and can
literally save lives by preventing _altitude_ confusion errors.
