---
tags:
  - Level - Advanced
  - System - ISQ
  - System - SI
  - Feature - Affine Space
  - Feature - Custom Quantities
  - Feature - Text Formatting
  - Domain - Aerospace
  - Domain - Embedded Systems
  - Domain - Robotics
---

# Kalman Filter: the Examples of a Textbook

<!-- markdownlint-disable MD013 -->
**Library:**

- [`kalman.h`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman.h) - the equations of the filter, and vectors and matrices whose elements are different quantities

**Examples:**

- [`kalman_filter-example_1.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_1.cpp) - weighing a gold bar
- [`kalman_filter-example_2.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_2.cpp) - tracking an aircraft that flies at a constant _velocity_ (α-β filter)
- [`kalman_filter-example_3.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_3.cpp) - tracking an accelerating aircraft with the same filter
- [`kalman_filter-example_4.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_4.cpp) - tracking an accelerating aircraft (α-β-γ filter)
- [`kalman_filter-example_5.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_5.cpp) - estimating the _height_ of a building
- [`kalman_filter-example_6.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_6.cpp) - the _temperature_ of a liquid in a tank
- [`kalman_filter-example_7.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_7.cpp) - the _temperature_ of a heating liquid
- [`kalman_filter-example_8.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_8.cpp) - the same, with a higher process noise
- [`kalman_filter-example_9.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_9.cpp) - the _position_ of a vehicle on a plane
- [`kalman_filter-example_10.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_10.cpp) - the _altitude_ of a rocket, with an accelerometer as the control input
- [`kalman_filter-example_11.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_11.cpp) - the vehicle of Example 9 seen by a radar (extended Kalman filter)
- [`kalman_filter-example_12.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_12.cpp) - the _angle_ of a pendulum (extended Kalman filter)
- [`kalman_filter-example_13.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_13.cpp) - the radar of Example 11 (unscented Kalman filter)
- [`kalman_filter-example_14.cpp`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman_filter-example_14.cpp) - the pendulum of Example 12 (unscented Kalman filter)
<!-- markdownlint-enable MD013 -->

A Kalman filter estimates the state of a system, such as the _position_ and the
_velocity_ of an aircraft, from measurements that are never exact. In each step it
predicts the state from a model of the system, measures, and combines the two, trusting
each in proportion to how uncertain it is. Every variable of the filter has a unit: the
state, the measurement, the uncertainty of both (a _variance_ in m², m²/s², or °C²), and
the gain that weighs them.

The fourteen examples are the numerical examples 1 to 14 of Alex Becker's book [Kalman
Filter from the Ground Up](https://www.kalmanfilter.net/) (2nd edition), in the book's
order. Examples 1 to 10 are also on [kalmanfilter.net](https://www.kalmanfilter.net/).
The site gives the numbers of Examples 1 to 3 and 5 to 8, and leaves the full solutions
of Examples 4, 9, and 10 to the book. Each program uses the book's inputs, prints, for
each iteration, the quantities the book reports, and names each equation by its number in
the book, so a reader can step through a chapter and the program side by side.

## Reading the code next to the book

The book uses one-letter symbols. The code uses full names:

| Book                                     | Code                                                  | Meaning                                  |
|------------------------------------------|-------------------------------------------------------|------------------------------------------|
| $\hat{x}_{n,n}$                          | `estimate`                                            | the estimate of the state at step $n$    |
| $\hat{x}_{n+1,n}$                        | `prediction`                                          | the prediction of the next state         |
| $p_{n,n}$, $P_{n,n}$        | `estimate_variance`, `estimate_covariance`            | the uncertainty of the estimate          |
| $p_{n+1,n}$, $P_{n+1,n}$    | `prediction_variance`, `prediction_covariance`        | the uncertainty of the prediction        |
| $z_n$                                    | `measurement`, `measured`                             | the measurement                          |
| $r_n$, $R_n$                | `measurement_variance`, `measurement_covariance`      | the uncertainty of the measurement       |
| $K_n$                                    | `gain`                                                | the Kalman gain                          |
| $q$, $Q$                    | `process_noise_variance`, `process_noise`             | the uncertainty of the model             |
| $F$, $f$                    | `transition`, `dynamic_model`                         | the model of the system                  |
| $G$, $u_n$                  | `control`, `input`                                    | a known input, such as a measured _acceleration_ |
| $H$, $h$                    | `observation`, `measurement_model`                    | what the sensor sees of the state        |

Every program follows the book's cycle. Iteration zero initializes the estimate and
predicts the first state from it. Then each iteration measures, updates the estimate with
the measurement, and predicts the next state:

<!-- markdownlint-disable-next-line MD013 -->
![The cycle of a Kalman filter](kalman_filter_cycle.svg){style="width:90%;display:block;margin:0 auto"}

[`kalman.h`](https://github.com/mpusz/mp-units/blob/master/example/kalman_filter/kalman.h)
implements the equations under the book's names: `state_extrapolation`,
`covariance_extrapolation`, `kalman_gain`, `state_update`, and `covariance_update`.

## One variable at a time (chapters 3 to 5)

The first part of the book estimates one variable and its uncertainty with scalar
equations. Example 1 weighs a gold bar ten times. The bar doesn't change, so the
prediction is the last estimate, and the State Update Equation (3.3) with the gain
$\alpha_n = 1/n$ makes the estimate the average of the measurements so far:

```cpp title="kalman_filter-example_1.cpp" linenums="61"
--8<-- "example/kalman_filter/kalman_filter-example_1.cpp:61:74"
```

Examples 2 to 4 track an aircraft with the α-β and α-β-γ filters. The state has two or
three variables, and the book writes an equation for each, as the code does. The
_position_ is a point, and the _velocity_ is a delta:

```cpp title="kalman_filter-example_2.cpp" linenums="81"
--8<-- "example/kalman_filter/kalman_filter-example_2.cpp:81:96"
```

The _velocity_ update (3.6) divides the residual, the measured minus the predicted
_position_, by the track-to-track interval. Without the division by `interval`, the sum
would add a _length_ to a _velocity_, and the program wouldn't compile.

Examples 5 to 8 are the one-dimensional Kalman filter, which computes the gain from the
two uncertainties instead of fixing it. These four equations are the book's Tables 4.2 and
5.1:

```cpp title="kalman.h" linenums="58"
--8<-- "example/kalman_filter/kalman.h:58:93"
```

In Examples 6 to 8, the state is the _temperature_ of a liquid in °C, a point on the
Celsius scale. Its _variance_, in °C², is the square of a _temperature_ difference,
because a point can't be squared. The residual $z_n - \hat{x}_{n,n-1}$ is a difference of
two points, which the gain scales and the State Update Equation adds back to a point:

```cpp title="kalman_filter-example_6.cpp" linenums="64"
--8<-- "example/kalman_filter/kalman_filter-example_6.cpp:64:85"
```

Examples 7 and 8 measure a liquid that heats up, with a model that assumes a constant
_temperature_. With the small process noise of Example 7, the filter trusts the model too
much, and the estimate lags behind the true _temperature_. Example 8 raises the process
noise from 0.0001 °C² to 0.15 °C², and the estimate follows the measurements:

![Examples 7 and 8](kalman_filter_lag.svg){style="width:90%;display:block;margin:0 auto"}

## Vectors and matrices (chapter 9)

From chapter 9 on, the equations take vectors and matrices whose elements are different
quantities. `kalman::vector` holds a point or a delta for each state variable, and
`kalman::matrix` a `kalman::vector` for each row.

In a covariance matrix, the unit of an element is the product of the units of its row and
column variables. For a state $x$ of a _position_ in m and a _velocity_ in m/s, with
$[\,\cdot\,]$ standing for the units of the elements:

$$
[x] = \begin{bmatrix} \mathsf{m} \\ \mathsf{m/s} \end{bmatrix}
\qquad
[P] = \begin{bmatrix} \mathsf{m^2} & \mathsf{m^2/s} \\ \mathsf{m^2/s} & \mathsf{m^2/s^2} \end{bmatrix}
$$

The state transition matrix $F$ maps the state to the next state, so the unit of its
element is the unit of its row variable divided by the unit of its column variable. The
Kalman gain $K$ maps a measured _position_ to the state in the same way:

$$
F = \begin{bmatrix} 1 & \Delta t \\ 0 & 1 \end{bmatrix}
\qquad
[F] = \begin{bmatrix} 1 & \mathsf{s} \\ \mathsf{1/s} & 1 \end{bmatrix}
\qquad
[K] = \begin{bmatrix} 1 \\ \mathsf{1/s} \end{bmatrix}
$$

Each element of these matrices gets its type from the expression that computes it, so a
matrix product that would add m² to m²/s doesn't compile.

The five equations of chapter 9 take these vectors and matrices:

```cpp title="kalman.h" linenums="351"
--8<-- "example/kalman_filter/kalman.h:351:404"
```

The Kalman Gain Equation inverts $HPH^T + R$, a square matrix with one row for each
measured variable.

### A vehicle on a plane

Example 9 estimates the _position_, the _velocity_, and the _acceleration_ of a vehicle on
the X and Y axes, six state variables, from a sensor that measures both coordinates. The
model is the same on both axes, so the program builds each 6×6 matrix from one 3×3 block
with `kalman::block_diagonal`. The off-diagonal blocks are zeros in the units of the
block, which works because both axes use the same units:

```cpp title="kalman_filter-example_9.cpp" linenums="75"
--8<-- "example/kalman_filter/kalman_filter-example_9.cpp:75:90"
```

The loop is the cycle of the figure above, one function for each equation:

```cpp title="kalman_filter-example_9.cpp" linenums="112"
--8<-- "example/kalman_filter/kalman_filter-example_9.cpp:112:129"
```

The vehicle drives straight and then turns. The estimate starts at the origin with a
large uncertainty, so the first estimate is close to the first measurement:

![Example 9](kalman_filter_vehicle.svg){style="width:60%;display:block;margin:0 auto"}

### A rocket

Example 10 estimates the _altitude_ and the vertical _velocity_ of a rocket from an
altimeter. An accelerometer measures the rocket's _acceleration_ minus the gravitational
_acceleration_ $g$, and the filter takes its reading as the control input $u_n$, a known
input to the model instead of a measurement. At rest, the accelerometer reads 9.8 m/s²
upward, so the book adds $g = -9.8$ m/s² to its reading. The program defines the vertical
_velocity_ and _acceleration_ as rates of `isq::altitude`, so that $\Delta t$ times a
_velocity_ is an _altitude_ difference:

```cpp title="kalman_filter-example_10.cpp" linenums="46"
--8<-- "example/kalman_filter/kalman_filter-example_10.cpp:46:48"
```

The parameters of the filter use them:

```cpp title="kalman_filter-example_10.cpp" linenums="72"
--8<-- "example/kalman_filter/kalman_filter-example_10.cpp:72:85"
```

The control matrix $G$ is the vector that maps the _acceleration_ to a change of the
_altitude_ and of the _velocity_ over one time step: $\Delta t^2/2$ in s² and $\Delta t$
in s.

## Nonlinear models (chapter 13)

The extended Kalman filter handles a model that isn't linear. The State Extrapolation
Equation calls the dynamic model $f(x)$, and the State Update Equation calls the
measurement model $h(x)$. In the covariance and gain equations, the Jacobians of $f$ and
$h$, their derivatives by the state, take the places of $F$ and $H$. In `kalman.h`,
`state_extrapolation` and `state_update` take a function in place of the matrix, and the
other three equations are those of chapter 9.

### A radar

Example 11 tracks the vehicle of Example 9 with a radar at the origin. The radar measures
the _range_ $r$ to the vehicle and its _bearing_ $\varphi$, which aren't linear functions
of the coordinates:

```cpp title="kalman_filter-example_11.cpp" linenums="89"
--8<-- "example/kalman_filter/kalman_filter-example_11.cpp:89:105"
```

The second row of the Jacobian is the derivative of the _bearing_, in rad/m. A mistake in
it changes its unit. With `range` in place of `pow<2>(range)` in the denominator, the
element is in rad, the product $PH^T$ adds m²·rad to m·rad, and the program doesn't
compile. On `double`, the same mistake compiles, and nothing reports it.

The book gives the bearing error as 0.0087 rad. The book's Python code, which computed
its numbers, uses 0.5°, and the program does too: `(0.5 * deg).in(rad)`. The first
element of the covariance after the first step is then the book's 22.39 m². With
0.0087 rad, it would be 22.35 m².

### A pendulum

Example 12 estimates the _angle_ of a pendulum and its angular _velocity_ from the
horizontal _position_ of the bob, $L \sin\theta$. In Example 11, only the measurement
model is nonlinear. Here both are. The angular _acceleration_ of the pendulum is
$-(g/L)\sin\theta$:

```cpp title="kalman_filter-example_12.cpp" linenums="74"
--8<-- "example/kalman_filter/kalman_filter-example_12.cpp:74:96"
```

The library keeps the radian that the book's equations drop. $\sin\theta$ is a number, so
$-(g/L)\sin\theta$ is in 1/s², and the program multiplies it by 1 rad to get an angular
_acceleration_. The derivative of $L \sin\theta$ by the _angle_ is $L\cos\theta$ per
radian, in m/rad. Without either radian, the program doesn't compile.

## Without derivatives (chapter 14)

The unscented Kalman filter doesn't differentiate the models. For $N$ state variables, it
picks $2N + 1$ sigma points around the estimate, passes each of them through the model,
and takes the weighted mean and covariance of the results. The sigma points are the
estimate, and the estimate plus and minus each column of $\sqrt{(N + \kappa) P}$, or of
$\sqrt{(N + \lambda) P}$ in the modified algorithm:

```cpp title="kalman.h" linenums="506"
--8<-- "example/kalman_filter/kalman.h:506:518"
```

The square root is the matrix $L$ of the Cholesky decomposition $(N + \kappa) P = LL^T$.
Its element in row $i$ is in the unit of the state variable $i$, so a column of $L$ has
the units of the state vector, and the estimate plus a column is a state. For the radar of
Example 11, each column is in m, m/s, m/s², m, m/s, and m/s². `kalman::cholesky` converts
every element of the covariance to the unit of its row variable times the unit of its
column variable, so a covariance with m² where m²/s belongs doesn't compile.

The mean needs one more step, because the positions are points:

```cpp title="kalman.h" linenums="547"
--8<-- "example/kalman_filter/kalman.h:547:560"
```

Example 13 runs the radar of Example 11 with the book's original algorithm,
$N + \kappa = 3$, which gives the first of the 13 sigma points the weight −1. Example 14
runs the pendulum of Example 12 with the modified algorithm of section 14.8, with
$\alpha = 0.1$, $\beta = 2$, and $\kappa = 0$. Its first sigma point weighs −99 in the
mean and −96.01 in the covariance, and each of the other four weighs 25. The loop has the
book's measure, update, and predict steps, with the Unscented Transform where Examples 11
and 12 use the Jacobians:

```cpp title="kalman_filter-example_13.cpp" linenums="122"
--8<-- "example/kalman_filter/kalman_filter-example_13.cpp:122:146"
```

Given the measurements of Tables 14.5 and 14.6, the book's Python code gives the same
numbers as the programs. One number in the book has the wrong sign: in $\hat{x}_{2,2}$ of
Example 13, the _velocity_ on the X axis is −5.99 m/s in the book, and the book's Python
code gives 5.99 m/s from the measurements it generates. From the measurements of the
table, the program prints 5.96 m/s.

## The output against the book

Each program prints a table with a row for each iteration. Example 10 prints the
measurement, the measured _acceleration_, the estimate, the gain, and the uncertainty of
the estimate:

```text
 n |       zn |          an |                  x̂n,n |              Kn |                Pn,n (px, pxv, pv)
 1 |   6.43 m |  39.81 m/s² |       3.67 m 0.86 m/s | 0.57  0.134 1/s |  228.2 m²   53.7 m²/s 483.2 m²/s²
 2 |    1.3 m |  39.67 m/s² |       3.36 m 7.47 m/s | 0.42  0.255 1/s |  166.5 m²  101.9 m²/s 438.8 m²/s²
...
30 | 787.22 m |  39.94 m/s² |   797.07 m 215.67 m/s | 0.12  0.024 1/s |   49.3 m²    9.7 m²/s   2.6 m²/s²
```

The numbers of Examples 1 to 10 are those of the book's tables and iterations, up to the
rounding of the last digit. The numbers of Examples 11 to 14 come from the book's Python
code, which computes them from measurements it generates. The programs read the
measurements printed in the book's tables. Their gains and covariances agree with the
book's to within a unit in the last printed digit, apart from a misprint in Example 11,
where the book repeats the upper-left block of P1,1 in the lower-right one. Their
estimates can differ from the book's from the second significant digit on.

## What the examples leave out

The book teaches the filter on small systems, and the examples follow it. A filter in
production needs more:

- `kalman.h` inverts only a 1×1 or a 2×2 matrix, so a filter can process at most two
  measurements at a time.
- The examples use a fixed time step, and the size of every vector and matrix is fixed at
  compile time.
- Numerical care, such as a covariance kept in factorized form, is left out. The
  covariance update of Examples 9 to 12 uses the Joseph form, as the book does. In exact
  arithmetic, it keeps the covariance symmetric and positive semidefinite for any gain.
  Nothing checks that the covariance stays positive definite: if it doesn't,
  `kalman::cholesky` takes the square root of a negative number, and every estimate prints
  as NaN.
- The _bearings_ of the sigma points are averaged as plain numbers. A target at a
  _bearing_ near ±π, where `atan2` wraps around, needs an angular mean. Example 13 never
  gets there.

For a production filter with units, François Carouge's
[Kalman](https://github.com/FrancoisCarouge/Kalman) library comes with example
backends for mp-units.
