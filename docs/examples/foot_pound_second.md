---
tags:
- Level - Intermediate
- System - Imperial
- System - SI
- Feature - Multi-System Units
- Feature - Unit Conversions
- Feature - Text Formatting
- Domain - Engineering
---

# Working with Imperial and FPS Units

[Try it live on Compiler Explorer](godbolt){ .md-button }

Three battleships of the Second World War, from the German, the American, and the British
navies, have their specifications in different units. The example gives the Bismarck in
meters, tonnes, kilometers per hour, and kilowatts. The Iowa and the King George V are in
feet and inches, long tons, knots, and horsepower, the units of the US Navy and the Royal
Navy. To compare them, the figures have to be in common units. This example stores each
ship in a `Ship` structure and prints each figure in the unit it is stored in and in one
or two others.

## The units

The foot-pound-second (FPS) system builds its units from the foot, the pound, and the
second, as the SI builds its mechanical units from the meter, the kilogram, and the
second. Its unit of _force_ is the poundal (`pdl`), the _force_ that accelerates one pound
at one foot per second squared, so its unit of _power_ is the foot-poundal per second.
The horsepower in the output, `hp(I)`, is 33,000 ft lbf/min, where a pound-force (`lbf`)
is the _weight_ of one pound under standard gravity.

The _mass_ row shows two different tons. The `ton` is the imperial long ton of 2240
pounds, 1016.05 kg. The `t` is the metric tonne of 1000 kg. The Iowa's 57,540 long tons
are 58,463 tonnes.

## The ship

The `Ship` structure stores each figure in an FPS unit:

```cpp title="foot_pound_second.cpp" linenums="52"
--8<-- "example/foot_pound_second.cpp:52:65"
```

Each member also names its quantity: the draft is a _height_, the beam a _breadth_, and
the caliber of the main guns a _diameter_.

The ships are created in the units of their navies:

```cpp title="foot_pound_second.cpp" linenums="94"
--8<-- "example/foot_pound_second.cpp:94:125"
```

The Bismarck's figures are in metric units, and the library converts each one to the FPS
unit of its member when the structure is built. The draft and the beam of the Iowa and
the King George V add feet and inches, such as `37. * ft + 2. * in`.

## Printing in other units

`fmt_line` prints a quantity in its own unit and then in each unit passed as a template
argument:

```cpp title="foot_pound_second.cpp" linenums="67"
--8<-- "example/foot_pound_second.cpp:67:72"
```

`print_details` picks the units for each row:

```cpp title="foot_pound_second.cpp" linenums="74"
--8<-- "example/foot_pound_second.cpp:74:90"
```

A floating ship displaces its own _mass_ of water, so the _volume_ underwater is the
_mass_ of the ship divided by the _density_ of that water. The example uses 62.4 lb/ft³,
the _density_ of fresh water. Sea water is about 2.5 % denser, so a ship at sea displaces
a smaller _volume_ than the output shows.

## Output

```text
KMS Bismarck, defined in appropriate units from the metric system
length               :              823.49 ft,           274.50 yd,            251.00 m
draft                :               30.51 ft,            10.17 yd,              9.30 m
beam                 :              118.11 ft,            39.37 yd,             36.00 m
mass                 :        110892517.88 lb,        49505.59 ton,          50300.00 t
speed                :             51.04 ft/s,            30.24 kn,          56.00 km/h
power                : 2621018306.65 ft pdl/s,     148115.89 hp(I),        110450.00 kW
main guns            :               14.96 in,           380.00 mm
fire shells weighing :             1763.70 lb,            0.79 ton,           800.00 kg
fire shells at       :           2690.29 ft/s,        1834.29 mi/h,        2952.00 km/h
volume underwater    :         1777123.68 ft³,         50322.54 m³,       50322538.73 L


USS Iowa, defined in appropriate units from the foot-pound-second system
length               :              860.00 ft,           286.67 yd,            262.13 m
draft                :               37.17 ft,            12.39 yd,             11.33 m
beam                 :              108.17 ft,            36.06 yd,             32.97 m
mass                 :        128889600.00 lb,        57540.00 ton,          58463.34 t
speed                :             55.70 ft/s,            33.00 kn,          61.12 km/h
power                : 3751494061.68 ft pdl/s,     212000.00 hp(I),        158088.37 kW
main guns            :               16.00 in,           406.40 mm
fire shells weighing :             2700.00 lb,            1.21 ton,          1224.70 kg
fire shells at       :           2690.00 ft/s,        1834.09 mi/h,        2951.68 km/h
volume underwater    :         2065538.46 ft³,         58489.54 m³,       58489535.75 L


HMS King George V, defined in appropriate units from the foot-pound-second system
length               :              745.08 ft,           248.36 yd,            227.10 m
draft                :               33.62 ft,            11.21 yd,             10.25 m
beam                 :              103.21 ft,            34.40 yd,             31.46 m
mass                 :         94628800.00 lb,        42245.00 ton,          42922.90 t
speed                :             47.77 ft/s,            28.30 kn,          52.41 km/h
power                : 1946529937.66 ft pdl/s,     110000.00 hp(I),         82026.99 kW
main guns            :               14.00 in,           355.60 mm
fire shells weighing :             1590.00 lb,            0.71 ton,           721.21 kg
fire shells at       :           2483.00 ft/s,        1692.95 mi/h,        2724.55 km/h
volume underwater    :         1516487.18 ft³,         42942.13 m³,       42942134.82 L
```

The first column is what the structure stores, except for the _volume_, which is computed.
The Bismarck's 251 m became 823.49 ft and its 50,300 t became 110,892,517.88 lb. A
horsepower is about 17,700 ft pdl/s, so the _power_ in foot-poundals per second has ten
digits.
