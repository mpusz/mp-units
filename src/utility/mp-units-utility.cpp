// The MIT License (MIT)
//
// Copyright (c) 2018 Mateusz Pusz
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

module;

#include <mp-units/bits/core_gmf.h>
// Needed only by this component (utility/random.h, utility/uncertain.h); keeping it out of the shared GMF keeps every
// other component's BMI from serializing a library it never uses.
#if MP_UNITS_HOSTED && !defined(MP_UNITS_IMPORT_STD)
#include <atomic>  // utility/uncertain.h
#include <random>
#endif
#if MP_UNITS_HOSTED && !defined(MP_UNITS_IMPORT_STD) && defined(__cpp_impl_reflection)
#include <vector>  // utility/opposites_consistent.h
#endif

export module mp_units.utility;

export import mp_units.core;
export import mp_units.systems;
#ifdef MP_UNITS_IMPORT_STD
import std;
#endif

#define MP_UNITS_IN_MODULE_INTERFACE

#if MP_UNITS_HOSTED
#include <mp-units/utility/cartesian_tensor.h>
#include <mp-units/utility/cartesian_vector.h>
#include <mp-units/utility/opposites_consistent.h>
#include <mp-units/utility/polar_vector.h>
#include <mp-units/utility/random.h>
#include <mp-units/utility/spherical_vector.h>
#include <mp-units/utility/uncertain.h>
#endif
