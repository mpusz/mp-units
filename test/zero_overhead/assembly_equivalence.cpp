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

#include <mp-units/systems/si.h>

extern "C" __attribute__((noinline)) double mp_units_speed(double distance, double duration)
{
  return ((distance * mp_units::si::metre) / (duration * mp_units::si::second))
    .numerical_value_in(mp_units::si::metre / mp_units::si::second);
}

extern "C" __attribute__((noinline)) double plain_speed(double distance, double duration)
{
  return distance / duration;
}

extern "C" __attribute__((noinline)) double mp_units_area(double width, double height)
{
  return ((width * mp_units::si::metre) * (height * mp_units::si::metre))
    .numerical_value_in(mp_units::si::metre * mp_units::si::metre);
}

extern "C" __attribute__((noinline)) double plain_area(double width, double height) { return width * height; }
