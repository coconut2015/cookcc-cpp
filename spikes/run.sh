#!/bin/sh
# Copyright 2026 Heng Yuan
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

# Build the M0 spike and run it on each input. Output goes to spikes/out/.
set -e
cd "$(dirname "$0")"
LLVM=${LLVM:-/usr/lib/llvm-22}
mkdir -p out
clang++-22 -std=c++20 -Wall -Wextra -O0 -g -I"$LLVM/include" scan.cpp -o out/scan \
    -L"$LLVM/lib" -lclang -Wl,-rpath,"$LLVM/lib"
out/scan placement.hpp > out/placement.txt
out/scan --types types.hpp > out/types.txt
out/scan macros.hpp > out/macros.txt
# CRTP: Derived's nested types work in member function bodies, not at class scope
clang++-22 -std=c++17 -Wall -Wextra -Werror crtp.cpp -o out/crtp && out/crtp
g++-15 -std=c++17 -Wall -Wextra -Werror crtp.cpp -o out/crtp && out/crtp
if clang++-22 -std=c++17 -DAT_CLASS_SCOPE crtp.cpp -o out/crtp 2> /dev/null; then
    echo "unexpected: AT_CLASS_SCOPE compiled"
    exit 1
fi
echo done
