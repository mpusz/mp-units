#!/usr/bin/env python3
# The MIT License (MIT)
#
# Copyright (c) 2018 Mateusz Pusz
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

"""Install `.github/conan/settings_user.yml` with one more compiler version.

A trunk compiler is newer than any version Conan knows, so the trunk builds add its version
to the list before Conan validates `-s compiler.version`.

Usage: conan_settings_user.py <conan home> <compiler> <version>
"""

import sys
from pathlib import Path

import yaml

home, compiler, version = sys.argv[1:]
source = Path(".github/conan/settings_user.yml")
settings = yaml.safe_load(source.read_text(encoding="utf-8"))
versions = settings["compiler"].setdefault(compiler, {}).setdefault("version", [])
if version not in versions:
    versions.append(version)
(Path(home) / source.name).write_text(yaml.safe_dump(settings), encoding="utf-8")
