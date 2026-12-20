#!/usr/bin/env python3
# Copyright (c) 2026, Heng Yuan
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

"""Writes texts whose tokens have a known length, for compare.py.

  lengths.py <directory for the texts>

name-<n>.txt has names and string-<n>.txt has strings with n chars on average, up to a
quarter more or less, with a space after each. See ../README.md.
"""

import pathlib
import random
import string
import sys

LENGTHS = [4, 6, 8, 12, 16, 24, 32, 64]
SIZE = 8 << 20


def main ():
    if len (sys.argv) != 2:
        sys.exit (__doc__)
    target = pathlib.Path (sys.argv[1])
    target.mkdir (parents=True, exist_ok=True)
    for kind, quote in (('name', ''), ('string', "'")):
        for length in LENGTHS:
            choice = random.Random (42)
            parts = []
            size = 0
            while size < SIZE:
                count = length + choice.randint (-(length // 4), length // 4) - 2 * len (quote)
                word = ''.join (choice.choices (string.ascii_lowercase, k=count))
                parts.append (quote + word + quote + ' ')
                size += len (parts[-1])
            (target / ('%s-%d.txt' % (kind, length))).write_bytes (''.join (parts).encode ('ascii'))


main ()
