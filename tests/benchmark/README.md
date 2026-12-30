# Lexer benchmarks

Two comparisons, which are not part of the test suite: two versions of cookcc-cpp, and cookcc-cpp with
other lexer generators.

## Two versions of cookcc-cpp

`bench.sh` compares the speed of the lexers that two versions of cookcc-cpp generate for `sql.hpp`, the
SQL grammar of CookCC's own benchmark.

```sh
COOKCC_JAR=cookcc.jar CXX="clang++-22 g++-15" ./bench.sh old/cookcc-cpp new/cookcc-cpp [<text file>...]
```

For each compiler, lexer table and input it prints the fastest pass of each lexer. `short` is 32 MB
of SQL with short tokens, and `long` has long comments, strings and identifiers. A file adds real text;
CookCC's `tests/benchmark/make_corpus.py` builds one. The two lexers take turns, and the script
stops with `MISMATCH` if they find different tokens. `TABLES` picks the tables and `RUNS` the number
of runs.

### Pre-multiplied rows, 2026-12-19

Before (a), a transition was `next[state * columns + symbol]`. After (b), a state is the offset of
its row, as in CookCC's Java lexers. 32 MB passes on an Intel Core Ultra 9 275HX in WSL, `-O2`, 5 runs
of 2 passes. `corpus` is Python, Markdown and Java text. `compressed` did not change, so its rows
show the noise.

| Table | Input | clang 22: a, b (ms) | | gcc 15: a, b (ms) | |
|---|---|---|---|---|---|
| `full` | short | 118.4, 113.2 | -4% | 117.9, 115.6 | -2% |
| `full` | long | 62.0, 55.2 | -11% | 61.8, 57.1 | -8% |
| `full` | corpus | 111.7, 110.2 | -1% | 115.8, 113.9 | -2% |
| `ecs` | short | 132.2, 116.6 | -12% | 134.2, 116.6 | -13% |
| `ecs` | long | 69.8, 49.3 | -29% | 70.6, 50.8 | -28% |
| `ecs` | corpus | 128.6, 116.0 | -10% | 132.4, 117.8 | -11% |
| `compressed` | short | 180.7, 180.5 | 0% | 178.8, 177.0 | -1% |
| `compressed` | long | 106.4, 106.1 | 0% | 128.0, 127.8 | 0% |
| `compressed` | corpus | 177.0, 177.8 | 0% | 174.6, 177.8 | +2% |

The code and tables of the SQL lexer, with 898 states, take 937 KB with `full` (473 KB before), 90 KB
with `ecs` (89 KB) and 19 KB with `compressed`. A table with more than 65535 entries needs 4 bytes
for each instead of 2.

### No accept check per char, 2026-12-19

Before, the lexer remembered the last match at each char, and each rule had a `case` of its own. After,
it goes back for the longest match only if it read too far, and rules with the same function share a
`case`. The change of the time, on the same computer, 4 runs of 2 passes:

| Table | Input | clang 22 | gcc 15 |
|---|---|---|---|
| `full` | short | -9% | -20% |
| `full` | long | -14% | -18% |
| `full` | corpus | -15% | -31% |
| `ecs` | short | -9% | -16% |
| `ecs` | long | -2% | -6% |
| `ecs` | corpus | -14% | -29% |
| `compressed` | short | -10% | -18% |
| `compressed` | long | -3% | -8% |
| `compressed` | corpus | -13% | -18% |

### Actions in yyLex (), 2026-12-19

Before, `yyLex ()` called a function, `yyAction ()`, that chose the action of each token. After, the
`switch` is in `yyLex ()` itself. The change of the time, from measurements before and after the
change, with the fastest of 7 runs of 2 passes. The actions have code of their own (`--distinct-actions`):

| Table | Input | clang 22 | gcc 15 | MSVC 19.52 |
|---|---|---|---|---|
| `full` | short | -4% | -7% | -2% |
| `full` | long | 0% | +2% | -1% |
| `full` | corpus | -9% | -12% | -4% |
| `ecs` | short | -3% | -9% | -4% |
| `ecs` | long | +1% | -11% | -1% |
| `ecs` | corpus | -8% | -14% | -4% |
| `compressed` | short | -4% | -5% | -2% |
| `compressed` | long | -1% | -1% | 0% |
| `compressed` | corpus | -7% | -5% | -2% |

If the actions only return their token, the time on `corpus` changed by -6 to -7% with clang, +1 to +4%
with gcc and 0 to +1% with MSVC. The lexers of the other generators, which did not change, differ by up to
5% between the two measurements.

## Other lexer generators

`generators/compare.py` compares the lexers of cookcc-cpp, flex, flexc++, RE/flex and re2c. It writes
the rules of `sql.hpp` as a grammar for each ([grammars.py](generators/grammars.py)), builds them all with
[main.cpp](generators/main.cpp), and times them. It stops with `MISMATCH` if two of them find
different tokens or match a token by different rules. A generator that is not installed is left out.

```sh
sudo apt install flex re2c flexc++
git clone -b v6.5.0 https://github.com/Genivia/RE-flex
for cxx in clang++-22 g++-15; do
    cmake -S RE-flex -B reflex-$cxx -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=$cxx
    cmake --build reflex-$cxx
done
python3 <cookcc>/tests/benchmark/make_corpus.py corpus.txt 32 /usr/lib/python3.14 <cookcc> <cookcc>

generators/compare.py --tool <cookcc-cpp> --jar <cookcc.jar> --cxx clang++-22,g++-15 \
    --reflex reflex-g++-15/reflex --reflex-include RE-flex/include \
    --reflex-lib "$PWD/reflex-{cxx}/libreflex.a" corpus.txt
```

With `--distinct-actions`, each action has a piece of code of its own ([work.hpp](generators/work.hpp)).
Without it, the actions only return their token, and compilers turn the action `switch` of some lexers
into a table lookup, which makes them faster than they are in most programs. `compare.py --help` lists the
other options. A run takes about ten minutes. Do not use the computer for other work meanwhile.

### On Windows and other computers

The generators do not have to be installed where the lexers run. `--generate` only writes the lexers, and
`--generated` compiles and measures those:

```sh
generators/compare.py --generate lexers-distinct --distinct-actions --tool ... --jar ... --reflex ...
```

For MSVC, in a "x64 Native Tools Command Prompt", with the library of RE/flex built by MSVC:

```bat
py generators\compare.py --generated lexers-distinct --cxx cl --json windows-distinct.json ^
    --reflex-include RE-flex\include --reflex-lib reflex.lib corpus.txt
```

Without that library, delete the directories `16-reflex` to `18-reflex` first, to leave RE/flex out.

### Real files

`--language source` compares lexers for C, C++ and Java, and `--language json` lexers for JSON. They read only
the files given. The rules are in [grammars.py](generators/grammars.py), and each comment is one token. The
files of the results, with the sources of the JDK unpacked to `jdk`:

```sh
take () { sort | sort -R --random-source=/dev/zero | xargs -d '\n' cat | head -c 16M > $1.txt; }
find /usr/src/linux-headers-*/include -name '*.h' -type f | take c
find /usr/include/c++/15 /usr/lib/llvm-22/include -type f ! -path '*/c++/v1/*' \
    \( -name '*.h' -o -name '*.tcc' -o ! -name '*.*' \) | take cpp
find jdk/java.base/java -name '*.java' | take java
find /usr/share/iso-codes/json /usr/lib/dotnet/sdk -name '*.json' | take json

generators/compare.py --language source --distinct-actions --tool ... c.txt cpp.txt java.txt
generators/compare.py --language json --distinct-actions --tool ... --passes 10 json.txt
```

### Long tokens

`generators/lengths.py` writes texts of names and of strings with 4 to 64 chars, to see from which length
`--long-tokens` pays off:

```sh
generators/lengths.py lengths
generators/compare.py --generated lexers-distinct --only cookcc --size 2 --cxx clang++-22,g++-15 \
    --json lengths.json lengths/*.txt
```

### Charts

`--json` saves the time of the fastest pass of each run. `generators/charts.py` draws the charts of the performance page
from those files:

```sh
generators/charts.py ../../docs_src/reference/performance results/wsl-distinct.json \
    results/wsl-plain.json results/windows-distinct.json results/windows-plain.json
generators/charts.py ../../docs_src/reference/performance/mac results/mac-distinct.json \
    results/mac-plain.json
```

### Results, 2026-12-20

The time of one pass in ms, less is better. On an Intel Core Ultra 9 275HX, `-O2` or `/O2`, the fastest of
7 runs of 2 passes, with clang and gcc in WSL and with MSVC on Windows. `short` and `long` are 34 MB of SQL
with short and with long tokens, and `corpus` is 34 MB of Python, Markdown and Java text. KB is what the
lexer adds to the program. flex 2.6.4, flexc++ 2.17.01, RE/flex 6.5.0, re2c 4.4. flexc++ reads only
streams. [results](results) has all times. The performance page of the user guide,
[docs_src/reference/performance.rst](../../docs_src/reference/performance.rst), explains the results.

The lexers with `long_tokens` were generated with `--long-tokens`.

The median run was 1 to 2% slower than the fastest on average, and 5% at most.

`--distinct-actions`, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 113.5 | 47.3 | 98.7 | 115.6 | 50.6 | 102.3 | 913 |
| cookcc-cpp ecs | 118.0 | 48.5 | 102.2 | 121.0 | 50.7 | 106.0 | 85 |
| cookcc-cpp compressed | 167.3 | 103.6 | 155.9 | 171.0 | 107.1 | 163.7 | 16 |
| cookcc-cpp full long_tokens | 115.5 | 13.0 | 114.3 | 117.6 | 16.0 | 115.8 | 913 |
| cookcc-cpp ecs long_tokens | 112.9 | 15.7 | 100.4 | 116.8 | 18.6 | 103.6 | 85 |
| cookcc-cpp compressed long_tokens | 163.8 | 38.7 | 158.5 | 165.9 | 41.3 | 162.8 | 17 |
| flex -Cf | 108.6 | 49.4 | 100.1 | 108.9 | 53.2 | 103.4 | 470 |
| flex -CF | 115.2 | 59.9 | 104.5 | 117.1 | 64.6 | 110.2 | 657 |
| flex -Cfe | 118.8 | 62.6 | 111.5 | 122.4 | 66.1 | 114.2 | 89 |
| flex -Ce | 167.2 | 115.4 | 161.5 | 169.1 | 120.0 | 166.4 | 21 |
| flex -Cem | 173.1 | 120.2 | 173.5 | 174.8 | 124.9 | 177.3 | 21 |
| flex C++ -Cf | 112.1 | 51.9 | 105.4 | 111.3 | 53.9 | 106.4 | 475 |
| flex C++ -Cfe | 122.8 | 63.7 | 114.6 | 123.9 | 66.0 | 118.9 | 95 |
| flex C++ -Cem | 172.0 | 124.8 | 170.8 | 175.5 | 124.3 | 174.6 | 27 |
| flexc++ |  |  |  | 3643.8 | 386.6 | 4252.7 | 244 |
| RE/flex | 249.1 | 72.3 | 295.9 | 251.9 | 75.5 | 303.6 | 337 |
| RE/flex --full | 246.6 | 72.1 | 295.4 | 247.8 | 75.9 | 301.0 | 359 |
| RE/flex --fast | 187.1 | 41.4 | 201.8 | 189.2 | 46.2 | 203.6 | 384 |
| re2c | 68.5 | 15.7 | 82.2 | 77.3 | 19.3 | 94.0 | 228 |

`--distinct-actions`, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 111.5 | 47.1 | 95.1 | 112.8 | 49.6 | 97.7 | 916 |
| cookcc-cpp ecs | 116.7 | 47.4 | 99.4 | 118.7 | 50.8 | 101.6 | 88 |
| cookcc-cpp compressed | 161.0 | 116.4 | 157.2 | 162.8 | 119.3 | 160.2 | 20 |
| cookcc-cpp full long_tokens | 110.8 | 13.8 | 97.7 | 112.5 | 16.4 | 101.0 | 916 |
| cookcc-cpp ecs long_tokens | 117.2 | 16.7 | 100.8 | 120.3 | 18.8 | 104.5 | 89 |
| cookcc-cpp compressed long_tokens | 160.8 | 41.4 | 157.0 | 168.1 | 44.8 | 163.1 | 21 |
| flex -Cf | 109.1 | 53.8 | 98.7 | 112.0 | 57.4 | 101.5 | 468 |
| flex -CF | 122.4 | 62.7 | 104.4 | 124.6 | 66.4 | 108.7 | 655 |
| flex -Cfe | 123.0 | 65.5 | 111.4 | 124.9 | 69.5 | 114.0 | 88 |
| flex -Ce | 200.0 | 117.5 | 199.5 | 201.4 | 122.2 | 202.4 | 20 |
| flex -Cem | 198.9 | 119.1 | 202.1 | 203.5 | 125.1 | 204.7 | 19 |
| flex C++ -Cf | 109.6 | 55.8 | 103.6 | 111.5 | 57.0 | 101.9 | 477 |
| flex C++ -Cfe | 123.8 | 68.5 | 112.9 | 125.8 | 69.3 | 114.7 | 97 |
| flex C++ -Cem | 166.0 | 126.0 | 165.5 | 169.7 | 128.0 | 167.1 | 29 |
| flexc++ |  |  |  | 3613.1 | 395.9 | 4204.4 | 252 |
| RE/flex | 225.6 | 85.2 | 283.3 | 230.4 | 88.0 | 287.8 | 368 |
| RE/flex --full | 223.2 | 84.3 | 283.0 | 225.6 | 87.9 | 286.8 | 389 |
| RE/flex --fast | 165.6 | 42.0 | 181.3 | 166.6 | 42.1 | 182.1 | 459 |
| re2c | 128.8 | 23.6 | 146.5 | 85.7 | 29.9 | 96.8 | 133 |

`--distinct-actions`, MSVC 19.52, on Windows:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 113.0 | 45.7 | 98.8 | 128.8 | 59.7 | 114.8 | 914 |
| cookcc-cpp ecs | 116.8 | 45.9 | 102.1 | 131.9 | 59.8 | 117.1 | 86 |
| cookcc-cpp compressed | 163.3 | 119.0 | 159.9 | 178.2 | 134.2 | 175.1 | 18 |
| cookcc-cpp full long_tokens | 110.5 | 12.7 | 97.2 | 125.2 | 26.8 | 113.4 | 914 |
| cookcc-cpp ecs long_tokens | 115.7 | 15.3 | 100.2 | 130.2 | 29.8 | 115.7 | 87 |
| cookcc-cpp compressed long_tokens | 153.4 | 46.8 | 150.4 | 168.6 | 61.0 | 165.5 | 18 |
| flex -Cf | 107.6 | 52.9 | 97.3 | 118.4 | 63.5 | 108.9 | 470 |
| flex -CF | 110.1 | 53.8 | 96.5 | 120.7 | 64.1 | 108.2 | 658 |
| flex -Cfe | 119.3 | 63.6 | 107.0 | 130.3 | 74.2 | 118.0 | 90 |
| flex -Ce | 171.6 | 125.4 | 167.8 | 182.9 | 137.0 | 179.0 | 22 |
| flex -Cem | 174.7 | 126.2 | 174.3 | 184.2 | 137.8 | 182.5 | 22 |
| flex C++ -Cf | 112.2 | 55.0 | 103.2 | 126.3 | 68.6 | 118.6 | 481 |
| flex C++ -Cfe | 124.7 | 66.8 | 114.4 | 139.5 | 80.6 | 128.9 | 100 |
| flex C++ -Cem | 173.3 | 129.6 | 173.9 | 188.7 | 144.6 | 188.5 | 32 |
| flexc++ |  |  |  | 2100.7 | 653.8 | 2309.7 | 252 |
| RE/flex | 275.7 | 82.4 | 318.9 | 283.0 | 88.9 | 329.4 | 328 |
| RE/flex --full | 276.6 | 80.7 | 319.7 | 287.1 | 88.7 | 328.9 | 348 |
| RE/flex --fast | 220.7 | 51.2 | 257.4 | 230.2 | 56.8 | 264.3 | 351 |
| re2c | 72.9 | 14.6 | 88.1 | 101.8 | 37.1 | 119.8 | 150 |

Actions that only return, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 97.4 | 47.7 | 88.7 | 102.1 | 49.3 | 90.4 | 910 |
| cookcc-cpp ecs | 104.2 | 48.5 | 90.4 | 106.4 | 49.4 | 93.7 | 83 |
| cookcc-cpp compressed | 156.3 | 103.6 | 148.1 | 163.9 | 104.3 | 155.5 | 14 |
| cookcc-cpp full long_tokens | 103.6 | 12.9 | 97.3 | 106.0 | 15.6 | 100.1 | 911 |
| cookcc-cpp ecs long_tokens | 99.8 | 15.5 | 89.2 | 103.7 | 17.6 | 91.5 | 83 |
| cookcc-cpp compressed long_tokens | 152.5 | 38.3 | 150.2 | 155.4 | 40.6 | 152.6 | 15 |
| flex -Cf | 91.8 | 49.5 | 87.1 | 94.1 | 52.8 | 89.5 | 466 |
| flex -CF | 98.8 | 59.7 | 92.7 | 102.6 | 63.9 | 97.9 | 654 |
| flex -Cfe | 104.8 | 61.0 | 97.8 | 108.3 | 65.9 | 103.2 | 86 |
| flex -Ce | 156.7 | 115.3 | 147.0 | 163.4 | 117.0 | 152.8 | 18 |
| flex -Cem | 162.8 | 120.3 | 160.2 | 168.1 | 123.8 | 163.3 | 18 |
| flex C++ -Cf | 93.3 | 51.6 | 89.2 | 95.3 | 51.9 | 90.8 | 472 |
| flex C++ -Cfe | 104.5 | 64.0 | 99.6 | 106.4 | 66.2 | 100.4 | 92 |
| flex C++ -Cem | 160.5 | 122.2 | 155.1 | 164.5 | 124.2 | 162.0 | 23 |
| flexc++ |  |  |  | 3617.8 | 394.1 | 4142.9 | 242 |
| RE/flex | 245.6 | 72.0 | 294.1 | 253.9 | 76.2 | 303.9 | 337 |
| RE/flex --full | 246.2 | 72.2 | 294.0 | 252.7 | 74.5 | 297.6 | 359 |
| RE/flex --fast | 183.6 | 40.5 | 198.5 | 188.8 | 45.1 | 204.1 | 384 |
| re2c | 68.2 | 16.5 | 81.3 | 78.0 | 18.4 | 97.5 | 237 |

Actions that only return, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 101.3 | 54.6 | 90.8 | 103.3 | 55.4 | 92.5 | 914 |
| cookcc-cpp ecs | 108.0 | 54.3 | 95.0 | 110.3 | 57.1 | 97.3 | 86 |
| cookcc-cpp compressed | 155.9 | 120.1 | 153.5 | 156.9 | 122.0 | 155.6 | 18 |
| cookcc-cpp full long_tokens | 101.6 | 13.9 | 88.5 | 103.5 | 16.3 | 91.3 | 914 |
| cookcc-cpp ecs long_tokens | 106.4 | 16.7 | 92.1 | 109.8 | 19.1 | 95.8 | 87 |
| cookcc-cpp compressed long_tokens | 155.0 | 41.8 | 156.5 | 161.0 | 44.5 | 161.3 | 19 |
| flex -Cf | 98.0 | 53.0 | 88.9 | 100.6 | 58.5 | 91.9 | 467 |
| flex -CF | 109.3 | 63.0 | 95.7 | 113.8 | 68.5 | 99.7 | 655 |
| flex -Cfe | 108.1 | 66.5 | 101.0 | 111.3 | 71.2 | 105.3 | 87 |
| flex -Ce | 198.8 | 120.3 | 193.8 | 201.5 | 124.4 | 198.5 | 19 |
| flex -Cem | 195.7 | 120.2 | 194.3 | 198.3 | 127.7 | 200.5 | 18 |
| flex C++ -Cf | 95.9 | 57.3 | 87.6 | 96.8 | 58.3 | 89.0 | 476 |
| flex C++ -Cfe | 108.1 | 69.3 | 99.2 | 110.0 | 72.2 | 100.6 | 96 |
| flex C++ -Cem | 159.1 | 128.5 | 156.6 | 161.7 | 129.8 | 158.6 | 28 |
| flexc++ |  |  |  | 3607.3 | 400.3 | 4176.5 | 250 |
| RE/flex | 226.1 | 84.3 | 284.1 | 232.6 | 90.8 | 291.5 | 368 |
| RE/flex --full | 224.9 | 83.7 | 283.7 | 231.3 | 88.5 | 289.6 | 389 |
| RE/flex --fast | 165.5 | 41.4 | 181.6 | 165.4 | 43.0 | 184.1 | 459 |
| re2c | 128.7 | 22.4 | 146.6 | 91.3 | 30.0 | 99.2 | 138 |

Actions that only return, MSVC 19.52, on Windows:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 98.1 | 45.5 | 90.2 | 113.9 | 59.3 | 105.8 | 910 |
| cookcc-cpp ecs | 103.6 | 46.1 | 92.9 | 119.0 | 60.0 | 108.3 | 82 |
| cookcc-cpp compressed | 158.8 | 119.4 | 157.3 | 174.3 | 134.5 | 171.5 | 14 |
| cookcc-cpp full long_tokens | 97.6 | 12.7 | 87.2 | 112.6 | 27.4 | 102.5 | 910 |
| cookcc-cpp ecs long_tokens | 104.1 | 15.6 | 91.4 | 119.2 | 29.8 | 105.8 | 82 |
| cookcc-cpp compressed long_tokens | 148.8 | 46.8 | 148.2 | 164.0 | 61.1 | 162.6 | 14 |
| flex -Cf | 106.9 | 52.6 | 97.3 | 118.5 | 63.5 | 108.2 | 468 |
| flex -CF | 109.5 | 53.7 | 97.5 | 121.1 | 64.4 | 109.1 | 656 |
| flex -Cfe | 119.6 | 63.5 | 108.7 | 131.3 | 74.3 | 119.8 | 88 |
| flex -Ce | 171.5 | 125.4 | 168.3 | 183.6 | 137.9 | 179.9 | 19 |
| flex -Cem | 175.1 | 127.7 | 174.6 | 184.1 | 138.6 | 182.6 | 19 |
| flex C++ -Cf | 111.3 | 55.0 | 103.9 | 127.0 | 69.0 | 118.7 | 478 |
| flex C++ -Cfe | 124.9 | 66.6 | 114.6 | 140.5 | 81.6 | 128.8 | 98 |
| flex C++ -Cem | 173.7 | 129.6 | 173.2 | 189.3 | 144.9 | 188.6 | 30 |
| flexc++ |  |  |  | 2007.7 | 646.3 | 2258.9 | 249 |
| RE/flex | 279.8 | 81.7 | 325.2 | 287.8 | 88.3 | 330.7 | 325 |
| RE/flex --full | 281.3 | 81.9 | 324.5 | 291.5 | 90.1 | 331.3 | 346 |
| RE/flex --fast | 220.4 | 51.0 | 255.5 | 231.6 | 56.9 | 263.8 | 348 |
| re2c | 73.0 | 15.0 | 88.2 | 101.7 | 34.9 | 118.9 | 134 |

### Real files, 2026-12-20

The time of one pass in ms on the same computer, from memory (flexc++ from a file), with
`--distinct-actions`. The median run was 1 to 2% slower than the fastest on average, and 7% at most. The
times, also from files, are in `results/wsl-source.json`, `results/wsl-json.json`,
`results/windows-source.json` and `results/windows-json.json`.

| Text | MB | Tokens | Tokens of 8 chars or more | Chars in those |
|---|---|---|---|---|
| c: Linux 6.18 headers | 7.2 | 866851 | 17% | 80% |
| cpp: headers of libstdc++ 15 and LLVM 22 | 16.8 | 3059104 | 17% | 67% |
| java: `java.base` of JDK 17 | 16.8 | 1762383 | 18% | 83% |
| json: iso-codes and .NET SDK 10 | 2.4 | 498908 | 15% | 48% |

clang 22:

| Lexer | c | cpp | java | json |
|---|---|---|---|---|
| cookcc-cpp full | 12.4 | 35.6 | 29.1 | 2.8 |
| cookcc-cpp ecs | 12.9 | 37.0 | 29.8 | 3.0 |
| cookcc-cpp compressed | 23.6 | 61.3 | 54.9 | 6.7 |
| cookcc-cpp full long_tokens | 9.3 | 31.6 | 21.2 | 3.1 |
| cookcc-cpp ecs long_tokens | 9.4 | 30.8 | 21.2 | 2.5 |
| cookcc-cpp compressed long_tokens | 15.4 | 48.2 | 34.6 | 5.2 |
| flex -Cf | 13.3 | 36.8 | 30.8 | 3.1 |
| flex -CF | 15.5 | 40.8 | 35.8 | 3.5 |
| flex -Cfe | 15.8 | 42.9 | 37.2 | 3.6 |
| flex -Ce | 27.9 | 67.7 | 63.0 | 5.9 |
| flex -Cem | 28.9 | 71.7 | 66.4 | 6.7 |
| flex C++ -Cf | 17.8 | 37.8 | 35.0 | 3.4 |
| flex C++ -Cfe | 21.7 | 44.1 | 42.0 | 3.9 |
| flex C++ -Cem | 39.1 | 71.5 | 74.2 | 6.4 |
| flexc++ | 311.2 | 1062.6 | 646.8 | 170.3 |
| RE/flex | 34.3 | 91.3 | 73.4 | 10.3 |
| RE/flex --full | 34.2 | 90.2 | 73.0 | 10.0 |
| RE/flex --fast | 16.7 | 55.2 | 38.0 | 5.7 |
| re2c | 7.4 | 23.5 | 16.2 | 1.3 |

gcc 15:

| Lexer | c | cpp | java | json |
|---|---|---|---|---|
| cookcc-cpp full | 12.4 | 35.5 | 28.9 | 2.7 |
| cookcc-cpp ecs | 13.0 | 36.9 | 30.2 | 2.9 |
| cookcc-cpp compressed | 26.4 | 64.7 | 61.1 | 7.1 |
| cookcc-cpp full long_tokens | 8.8 | 29.4 | 20.2 | 2.2 |
| cookcc-cpp ecs long_tokens | 9.7 | 31.4 | 21.9 | 2.4 |
| cookcc-cpp compressed long_tokens | 16.1 | 49.7 | 37.4 | 5.2 |
| flex -Cf | 14.5 | 39.3 | 33.9 | 3.3 |
| flex -CF | 15.7 | 41.9 | 36.8 | 3.7 |
| flex -Cfe | 17.2 | 44.4 | 39.8 | 4.0 |
| flex -Ce | 30.3 | 76.8 | 69.1 | 9.7 |
| flex -Cem | 31.0 | 78.9 | 70.4 | 9.5 |
| flex C++ -Cf | 18.7 | 38.8 | 37.0 | 3.3 |
| flex C++ -Cfe | 21.8 | 45.1 | 44.0 | 4.1 |
| flex C++ -Cem | 40.6 | 71.8 | 77.1 | 6.7 |
| flexc++ | 318.3 | 1073.3 | 656.5 | 174.1 |
| RE/flex | 32.9 | 92.7 | 74.6 | 9.6 |
| RE/flex --full | 32.9 | 91.8 | 74.6 | 9.8 |
| RE/flex --fast | 14.3 | 51.4 | 33.1 | 5.0 |
| re2c | 5.7 | 16.9 | 13.1 | 1.2 |

MSVC 19.52:

| Lexer | c | cpp | java | json |
|---|---|---|---|---|
| cookcc-cpp full | 12.9 | 36.4 | 29.5 | 2.9 |
| cookcc-cpp ecs | 13.4 | 37.7 | 30.4 | 3.0 |
| cookcc-cpp compressed | 27.3 | 66.9 | 62.4 | 7.3 |
| cookcc-cpp full long_tokens | 9.0 | 29.5 | 20.1 | 2.2 |
| cookcc-cpp ecs long_tokens | 9.8 | 31.0 | 21.8 | 2.3 |
| cookcc-cpp compressed long_tokens | 17.0 | 48.9 | 38.3 | 5.6 |
| flex -Cf | 14.2 | 38.1 | 33.8 | 3.2 |
| flex -CF | 14.2 | 38.6 | 33.1 | 3.3 |
| flex -Cfe | 16.6 | 44.0 | 38.7 | 3.7 |
| flex -Ce | 30.1 | 72.1 | 69.1 | 6.8 |
| flex -Cem | 30.5 | 74.9 | 69.6 | 6.9 |
| flex C++ -Cf | 19.4 | 40.1 | 38.0 | 3.3 |
| flex C++ -Cfe | 22.8 | 46.2 | 45.3 | 3.7 |
| flex C++ -Cem | 41.7 | 74.5 | 78.7 | 6.9 |
| flexc++ | 240.4 | 726.0 | 527.1 | 110.1 |
| RE/flex | 37.1 | 101.5 | 80.1 | 11.7 |
| RE/flex --full | 37.6 | 102.1 | 80.6 | 11.8 |
| RE/flex --fast | 22.3 | 73.6 | 45.8 | 7.0 |
| re2c | 8.0 | 23.8 | 16.9 | 1.4 |

### The length of a token and `--long-tokens`, 2026-12-20

The change of the speed with `--long-tokens`, on the same computer, for texts of `lengths.py` in memory, with
`--distinct-actions`. The columns are the average length. The length varies by up to a quarter around it, and a
space follows each name or string. The times are in `results/wsl-lengths.json` and
`results/windows-lengths.json`.

| Compiler | Text | Table | 4 | 6 | 8 | 12 | 16 | 24 | 32 | 64 |
|---|---|---|---|---|---|---|---|---|---|---|
| clang 22 | names | `full` | -17% | -11% | +4% | +24% | +43% | +79% | +118% | +211% |
| clang 22 | names | `ecs` | -5% | +9% | +23% | +41% | +57% | +86% | +105% | +173% |
| clang 22 | names | `compressed` | -5% | +3% | +23% | +43% | +61% | +88% | +111% | +186% |
| clang 22 | strings | `full` | -13% | +3% | +11% | +33% | +45% | +84% | +114% | +206% |
| clang 22 | strings | `ecs` | -4% | +19% | +31% | +42% | +60% | +90% | +108% | +172% |
| clang 22 | strings | `compressed` | -14% | -1% | +19% | +54% | +75% | +102% | +130% | +185% |
| gcc 15 | names | `full` | -6% | -8% | +9% | +30% | +50% | +92% | +129% | +214% |
| gcc 15 | names | `ecs` | -6% | -6% | +10% | +26% | +42% | +79% | +101% | +162% |
| gcc 15 | names | `compressed` | -5% | +2% | +27% | +59% | +81% | +106% | +132% | +193% |
| gcc 15 | strings | `full` | -6% | +4% | +22% | +41% | +56% | +91% | +127% | +218% |
| gcc 15 | strings | `ecs` | -7% | +7% | +21% | +37% | +50% | +79% | +97% | +163% |
| gcc 15 | strings | `compressed` | -8% | +3% | +28% | +63% | +82% | +132% | +158% | +205% |
| MSVC 19.52 | names | `full` | -3% | +11% | +15% | +37% | +55% | +94% | +133% | +209% |
| MSVC 19.52 | names | `ecs` | -2% | +6% | +20% | +33% | +50% | +85% | +105% | +168% |
| MSVC 19.52 | names | `compressed` | 0% | +12% | +32% | +59% | +73% | +94% | +109% | +153% |
| MSVC 19.52 | strings | `full` | -2% | +11% | +18% | +39% | +58% | +96% | +129% | +216% |
| MSVC 19.52 | strings | `ecs` | -1% | +19% | +28% | +44% | +56% | +86% | +107% | +171% |
| MSVC 19.52 | strings | `compressed` | -4% | +6% | +29% | +62% | +80% | +98% | +112% | +165% |

### Results on a Mac, 2026-12-20

The same lexers, without RE/flex, on an Apple M6 with macOS 27.3 and Apple clang 21.0.0, `-O2`. The median
run was 2% slower than the fastest on average, and 5% at most.

The time of one pass in ms, for the same texts of 34 MB. `--distinct-actions`:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 90.8 | 43.3 | 67.5 | 95.5 | 47.4 | 73.1 | 911 |
| cookcc-cpp ecs | 90.8 | 37.3 | 67.1 | 95.6 | 42.2 | 73.8 | 83 |
| cookcc-cpp compressed | 139.8 | 85.4 | 108.4 | 143.4 | 88.8 | 112.3 | 14 |
| cookcc-cpp full long_tokens | 95.3 | 10.9 | 76.1 | 98.7 | 14.8 | 80.7 | 911 |
| cookcc-cpp ecs long_tokens | 96.2 | 12.4 | 79.0 | 99.3 | 16.4 | 84.0 | 83 |
| cookcc-cpp compressed long_tokens | 138.9 | 35.4 | 111.4 | 144.1 | 40.0 | 117.5 | 15 |
| flex -Cf | 92.1 | 47.2 | 74.2 | 95.2 | 50.6 | 78.3 | 467 |
| flex -CF | 95.4 | 48.8 | 74.8 | 99.8 | 51.3 | 79.2 | 655 |
| flex -Cfe | 102.2 | 53.7 | 81.1 | 105.9 | 56.6 | 84.9 | 87 |
| flex -Ce | 151.6 | 113.4 | 119.9 | 154.4 | 119.1 | 124.8 | 19 |
| flex -Cem | 143.7 | 104.8 | 118.3 | 145.4 | 108.2 | 123.7 | 19 |
| flex C++ -Cf | 92.1 | 47.8 | 75.1 | 98.0 | 51.6 | 80.4 | 471 |
| flex C++ -Cfe | 102.8 | 54.2 | 80.4 | 108.8 | 58.0 | 85.0 | 91 |
| flex C++ -Cem | 144.6 | 106.1 | 123.4 | 149.6 | 109.6 | 129.4 | 23 |
| flexc++ |  |  |  | 4269.2 | 448.7 | 5025.3 | 237 |
| re2c | 45.2 | 10.5 | 51.5 | 56.1 | 14.4 | 61.1 | 102 |

Actions that only return:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 82.8 | 38.7 | 55.5 | 88.4 | 42.7 | 61.2 | 909 |
| cookcc-cpp ecs | 84.3 | 33.2 | 56.6 | 88.1 | 38.0 | 61.3 | 81 |
| cookcc-cpp compressed | 134.1 | 88.2 | 107.7 | 138.7 | 92.3 | 111.1 | 12 |
| cookcc-cpp full long_tokens | 87.0 | 10.9 | 64.5 | 91.0 | 15.1 | 74.2 | 909 |
| cookcc-cpp ecs long_tokens | 89.6 | 12.7 | 68.1 | 93.5 | 17.1 | 72.0 | 82 |
| cookcc-cpp compressed long_tokens | 133.2 | 36.2 | 109.2 | 136.6 | 40.7 | 115.9 | 13 |
| flex -Cf | 80.9 | 47.1 | 62.6 | 86.0 | 48.4 | 64.7 | 465 |
| flex -CF | 85.3 | 46.0 | 64.0 | 89.9 | 50.0 | 66.7 | 653 |
| flex -Cfe | 93.0 | 53.5 | 71.5 | 97.4 | 55.3 | 72.5 | 85 |
| flex -Ce | 143.0 | 110.4 | 116.4 | 146.5 | 116.2 | 122.2 | 17 |
| flex -Cem | 137.1 | 104.3 | 110.7 | 139.3 | 107.7 | 117.0 | 16 |
| flex C++ -Cf | 81.7 | 47.3 | 62.0 | 87.4 | 49.3 | 66.0 | 469 |
| flex C++ -Cfe | 91.3 | 59.3 | 71.8 | 96.6 | 56.5 | 73.4 | 88 |
| flex C++ -Cem | 136.5 | 105.3 | 113.3 | 143.8 | 109.4 | 117.8 | 20 |
| flexc++ |  |  |  | 4323.8 | 445.8 | 5074.8 | 234 |
| re2c | 46.9 | 10.6 | 52.2 | 57.0 | 12.7 | 63.1 | 106 |

### Real files on a Mac, 2026-12-20

The same lexers as in [Real files](#real-files-2026-12-20), without RE/flex, on that Mac. The time of one
pass in ms from memory (flexc++ from a file), with `--distinct-actions`. The median run was 1%
slower than the fastest on average, and 4% at most. The times, also from files, are in
`results/mac-source.json` and `results/mac-json.json`.

| Text | MB | Tokens |
|---|---|---|
| c: `usr/include` of the macOS 27.3 SDK, without C++ | 16.8 | 2030487 |
| cpp: headers of libc++ in that SDK | 12.2 | 2445921 |
| java: `java.base` of JDK 27 | 16.8 | 1755415 |
| json: files of macOS | 16.2 | 1425213 |

Six of the 284 JSON files were left out, as they are UTF-16 or binary. Checked against four of the other
lexers, flexc++ found other tokens in four of those six files.

| Lexer | c | cpp | java | json |
|---|---|---|---|---|
| cookcc-cpp full | 26.1 | 21.6 | 27.5 | 16.1 |
| cookcc-cpp ecs | 24.0 | 21.0 | 25.2 | 14.4 |
| cookcc-cpp compressed | 52.3 | 38.3 | 51.8 | 25.4 |
| cookcc-cpp full long_tokens | 17.4 | 19.1 | 17.7 | 10.0 |
| cookcc-cpp ecs long_tokens | 18.1 | 19.6 | 18.6 | 10.2 |
| cookcc-cpp compressed long_tokens | 30.7 | 30.4 | 30.6 | 23.9 |
| flex -Cf | 28.8 | 24.3 | 30.2 | 22.3 |
| flex -CF | 29.7 | 24.2 | 31.0 | 22.9 |
| flex -Cfe | 32.7 | 27.2 | 34.2 | 25.3 |
| flex -Ce | 58.5 | 43.3 | 57.1 | 29.5 |
| flex -Cem | 57.8 | 44.7 | 58.6 | 46.5 |
| flex C++ -Cf | 30.3 | 30.5 | 33.3 | 40.6 |
| flex C++ -Cfe | 34.0 | 34.3 | 37.4 | 34.1 |
| flex C++ -Cem | 60.6 | 57.0 | 64.5 | 82.6 |
| flexc++ | 876.6 | 1034.0 | 771.8 | 639.2 |
| re2c | 11.2 | 11.2 | 11.7 | 7.8 |
