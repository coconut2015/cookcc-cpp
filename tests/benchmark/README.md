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

`--json` saves the time of the fastest pass of each run. `generators/charts.py` draws all charts of the user
guide from the files in [results](results):

```sh
generators/charts.py
```

### Results, 2027-01-01

The time of one pass in ms, less is better. On an Intel Core Ultra 9 275HX, `-O2` or `/O2`, the fastest of
7 runs of 2 passes, with clang and gcc in WSL and with MSVC on Windows. `short` and `long` are 34 MB of SQL
with short and with long tokens, and `corpus` is 34 MB of Python, Markdown and Java text. KB is what the
lexer adds to the program. flex 2.6.4, flexc++ 2.17.01, RE/flex 6.5.0, re2c 4.4. flexc++ reads only
streams. [results](results) has all times. The performance page of the user guide,
[docs_src/reference/performance.rst](../../docs_src/reference/performance.rst), explains the results.

The lexers with `long_tokens` were generated with `--long-tokens`.

The median run was 1% slower than the fastest on average, and 6% at most.

`--distinct-actions`, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 113.0 | 37.5 | 96.6 | 115.3 | 39.9 | 99.5 | 913 |
| cookcc-cpp ecs | 114.0 | 36.7 | 97.2 | 116.4 | 38.8 | 99.3 | 85 |
| cookcc-cpp compressed | 154.6 | 92.6 | 147.7 | 159.7 | 95.1 | 153.5 | 17 |
| cookcc-cpp full long_tokens | 111.1 | 12.4 | 96.9 | 113.7 | 14.8 | 99.8 | 913 |
| cookcc-cpp ecs long_tokens | 110.3 | 15.0 | 94.1 | 112.8 | 17.5 | 96.8 | 85 |
| cookcc-cpp compressed long_tokens | 149.7 | 36.7 | 141.2 | 152.1 | 39.0 | 143.5 | 18 |
| flex -Cf | 107.4 | 48.2 | 98.3 | 108.8 | 51.6 | 101.3 | 470 |
| flex -CF | 113.8 | 58.7 | 103.0 | 117.0 | 62.3 | 106.0 | 657 |
| flex -Cfe | 118.6 | 60.6 | 109.8 | 121.8 | 64.0 | 112.8 | 89 |
| flex -Ce | 164.6 | 112.3 | 161.1 | 168.8 | 116.9 | 163.1 | 21 |
| flex -Cem | 170.7 | 117.9 | 171.0 | 174.6 | 121.6 | 174.3 | 21 |
| flex C++ -Cf | 111.6 | 50.4 | 103.2 | 111.9 | 52.0 | 104.5 | 475 |
| flex C++ -Cfe | 122.2 | 62.8 | 113.8 | 124.1 | 63.7 | 115.9 | 95 |
| flex C++ -Cem | 171.6 | 119.4 | 169.8 | 174.9 | 121.8 | 173.5 | 27 |
| flexc++ |  |  |  | 3354.2 | 369.6 | 3875.5 | 244 |
| RE/flex | 246.1 | 71.9 | 295.6 | 248.4 | 74.8 | 299.7 | 337 |
| RE/flex --full | 245.3 | 72.3 | 293.1 | 246.0 | 75.3 | 295.0 | 359 |
| RE/flex --fast | 183.3 | 39.9 | 197.5 | 186.7 | 45.0 | 200.7 | 384 |
| re2c | 68.2 | 15.4 | 81.6 | 80.8 | 21.7 | 98.2 | 216 |

`--distinct-actions`, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 114.5 | 41.2 | 97.6 | 116.8 | 43.3 | 100.2 | 916 |
| cookcc-cpp ecs | 116.3 | 40.6 | 99.2 | 118.6 | 42.6 | 100.7 | 88 |
| cookcc-cpp compressed | 162.6 | 112.6 | 157.1 | 165.1 | 115.1 | 160.0 | 20 |
| cookcc-cpp full long_tokens | 111.9 | 13.4 | 97.6 | 114.5 | 15.6 | 98.9 | 916 |
| cookcc-cpp ecs long_tokens | 114.4 | 16.2 | 97.3 | 116.1 | 18.6 | 99.1 | 89 |
| cookcc-cpp compressed long_tokens | 152.2 | 37.1 | 148.7 | 157.4 | 39.8 | 151.3 | 21 |
| flex -Cf | 109.0 | 53.4 | 99.4 | 112.5 | 57.5 | 102.3 | 468 |
| flex -CF | 122.4 | 62.6 | 104.2 | 125.4 | 65.9 | 107.7 | 655 |
| flex -Cfe | 122.7 | 65.5 | 111.2 | 126.0 | 68.9 | 115.0 | 88 |
| flex -Ce | 201.6 | 117.1 | 202.3 | 203.9 | 121.1 | 205.7 | 20 |
| flex -Cem | 199.4 | 119.4 | 203.8 | 202.8 | 124.6 | 207.2 | 19 |
| flex C++ -Cf | 109.1 | 56.2 | 102.9 | 112.2 | 57.5 | 102.2 | 477 |
| flex C++ -Cfe | 124.5 | 68.0 | 112.6 | 126.4 | 69.4 | 114.2 | 97 |
| flex C++ -Cem | 166.9 | 125.2 | 166.5 | 169.3 | 127.4 | 169.0 | 29 |
| flexc++ |  |  |  | 3377.3 | 383.3 | 3918.2 | 252 |
| RE/flex | 226.9 | 85.8 | 284.2 | 228.8 | 88.6 | 288.2 | 368 |
| RE/flex --full | 223.0 | 83.9 | 284.1 | 224.4 | 87.0 | 285.6 | 389 |
| RE/flex --fast | 166.0 | 41.1 | 181.0 | 165.4 | 42.3 | 183.3 | 459 |
| re2c | 130.0 | 23.7 | 146.3 | 91.9 | 30.2 | 100.1 | 107 |

`--distinct-actions`, MSVC 19.52, on Windows:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 111.4 | 38.0 | 96.6 | 126.1 | 52.1 | 111.8 | 914 |
| cookcc-cpp ecs | 110.4 | 36.8 | 95.6 | 125.6 | 50.5 | 110.2 | 86 |
| cookcc-cpp compressed | 154.5 | 102.3 | 149.3 | 169.0 | 116.5 | 163.7 | 18 |
| cookcc-cpp full long_tokens | 108.9 | 12.4 | 94.6 | 123.9 | 26.6 | 111.7 | 914 |
| cookcc-cpp ecs long_tokens | 108.8 | 14.9 | 94.3 | 123.4 | 29.1 | 110.4 | 87 |
| cookcc-cpp compressed long_tokens | 146.0 | 45.5 | 140.7 | 161.0 | 59.3 | 157.0 | 18 |
| flex -Cf | 107.8 | 53.6 | 97.3 | 119.0 | 64.0 | 110.2 | 470 |
| flex -CF | 109.8 | 54.6 | 97.7 | 121.2 | 65.6 | 108.3 | 658 |
| flex -Cfe | 119.8 | 64.3 | 107.2 | 130.6 | 74.4 | 118.6 | 90 |
| flex -Ce | 172.7 | 126.0 | 169.0 | 185.1 | 136.1 | 181.1 | 22 |
| flex -Cem | 175.1 | 126.7 | 176.8 | 184.2 | 137.3 | 183.8 | 22 |
| flex C++ -Cf | 112.1 | 55.0 | 103.5 | 126.5 | 68.7 | 119.7 | 481 |
| flex C++ -Cfe | 125.1 | 66.7 | 115.2 | 140.7 | 81.1 | 130.8 | 100 |
| flex C++ -Cem | 174.2 | 129.8 | 175.2 | 188.4 | 144.1 | 189.8 | 32 |
| flexc++ |  |  |  | 2143.7 | 649.9 | 2436.8 | 252 |
| RE/flex | 280.2 | 83.8 | 321.3 | 286.3 | 90.6 | 340.6 | 328 |
| RE/flex --full | 279.4 | 81.6 | 325.3 | 293.5 | 88.5 | 334.9 | 348 |
| RE/flex --fast | 221.7 | 51.5 | 258.0 | 234.9 | 57.2 | 269.8 | 351 |
| re2c | 73.2 | 14.9 | 88.0 | 102.3 | 36.4 | 119.8 | 150 |

Actions that only return, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 97.1 | 37.0 | 84.6 | 102.2 | 39.7 | 87.7 | 911 |
| cookcc-cpp ecs | 97.1 | 36.3 | 83.1 | 102.1 | 38.6 | 86.5 | 83 |
| cookcc-cpp compressed | 145.1 | 91.7 | 141.5 | 150.6 | 94.7 | 146.6 | 15 |
| cookcc-cpp full long_tokens | 97.7 | 12.2 | 84.0 | 102.6 | 14.8 | 86.9 | 911 |
| cookcc-cpp ecs long_tokens | 95.7 | 14.9 | 80.7 | 101.1 | 17.6 | 84.1 | 83 |
| cookcc-cpp compressed long_tokens | 139.2 | 35.6 | 133.8 | 143.2 | 38.7 | 136.7 | 15 |
| flex -Cf | 91.8 | 48.6 | 86.6 | 95.6 | 52.4 | 89.1 | 466 |
| flex -CF | 99.4 | 58.6 | 92.8 | 104.1 | 62.8 | 97.1 | 654 |
| flex -Cfe | 105.3 | 60.5 | 98.2 | 109.9 | 64.3 | 101.5 | 86 |
| flex -Ce | 157.4 | 112.2 | 147.2 | 162.1 | 116.1 | 150.1 | 18 |
| flex -Cem | 162.8 | 117.1 | 159.8 | 168.1 | 121.7 | 162.5 | 18 |
| flex C++ -Cf | 93.3 | 50.4 | 88.1 | 96.3 | 52.0 | 90.4 | 472 |
| flex C++ -Cfe | 104.1 | 62.7 | 97.9 | 108.0 | 64.7 | 100.4 | 92 |
| flex C++ -Cem | 159.7 | 120.2 | 155.4 | 165.2 | 122.2 | 159.1 | 23 |
| flexc++ |  |  |  | 3305.2 | 369.3 | 3829.8 | 242 |
| RE/flex | 247.6 | 71.8 | 294.6 | 251.6 | 74.7 | 298.5 | 337 |
| RE/flex --full | 243.7 | 71.5 | 293.2 | 246.8 | 74.7 | 295.1 | 359 |
| RE/flex --fast | 183.3 | 40.6 | 198.1 | 188.6 | 45.1 | 200.5 | 384 |
| re2c | 68.4 | 15.8 | 81.8 | 80.8 | 20.5 | 97.3 | 223 |

Actions that only return, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 101.9 | 41.4 | 87.9 | 104.9 | 43.6 | 90.5 | 914 |
| cookcc-cpp ecs | 105.5 | 40.6 | 90.7 | 109.2 | 42.9 | 93.2 | 86 |
| cookcc-cpp compressed | 154.5 | 112.9 | 151.4 | 161.3 | 115.2 | 155.4 | 18 |
| cookcc-cpp full long_tokens | 99.3 | 13.3 | 85.7 | 103.2 | 15.4 | 88.2 | 914 |
| cookcc-cpp ecs long_tokens | 103.2 | 16.0 | 88.0 | 107.1 | 18.2 | 89.5 | 87 |
| cookcc-cpp compressed long_tokens | 146.9 | 39.6 | 144.6 | 151.5 | 41.3 | 146.8 | 19 |
| flex -Cf | 97.7 | 53.4 | 88.5 | 102.2 | 57.4 | 91.9 | 467 |
| flex -CF | 110.0 | 62.3 | 95.1 | 114.6 | 66.1 | 98.2 | 655 |
| flex -Cfe | 108.7 | 65.9 | 101.1 | 113.0 | 69.8 | 103.7 | 87 |
| flex -Ce | 198.3 | 116.9 | 195.1 | 203.8 | 121.8 | 197.3 | 19 |
| flex -Cem | 194.9 | 119.2 | 196.3 | 200.4 | 124.1 | 198.7 | 18 |
| flex C++ -Cf | 95.8 | 56.3 | 86.9 | 98.1 | 57.3 | 89.1 | 476 |
| flex C++ -Cfe | 107.6 | 68.4 | 99.7 | 111.5 | 70.1 | 101.3 | 96 |
| flex C++ -Cem | 159.1 | 124.8 | 156.6 | 162.8 | 126.7 | 159.1 | 28 |
| flexc++ |  |  |  | 3332.3 | 383.7 | 3866.3 | 250 |
| RE/flex | 226.3 | 86.1 | 283.7 | 229.6 | 89.7 | 288.6 | 368 |
| RE/flex --full | 224.8 | 84.3 | 283.7 | 227.0 | 87.0 | 286.2 | 389 |
| RE/flex --fast | 165.8 | 41.2 | 181.3 | 168.7 | 42.3 | 183.0 | 459 |
| re2c | 129.7 | 22.4 | 146.1 | 88.0 | 30.4 | 98.6 | 112 |

Actions that only return, MSVC 19.52, on Windows:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 97.5 | 37.9 | 84.0 | 112.0 | 52.8 | 101.1 | 910 |
| cookcc-cpp ecs | 99.7 | 36.3 | 85.3 | 114.9 | 50.5 | 99.6 | 82 |
| cookcc-cpp compressed | 150.2 | 102.2 | 145.6 | 165.1 | 116.7 | 161.1 | 14 |
| cookcc-cpp full long_tokens | 97.4 | 12.4 | 84.1 | 111.9 | 27.0 | 100.4 | 910 |
| cookcc-cpp ecs long_tokens | 97.6 | 14.7 | 84.5 | 112.4 | 28.7 | 99.4 | 82 |
| cookcc-cpp compressed long_tokens | 141.1 | 45.4 | 138.2 | 156.7 | 59.3 | 153.0 | 14 |
| flex -Cf | 106.9 | 52.7 | 97.3 | 118.5 | 63.2 | 109.0 | 468 |
| flex -CF | 109.4 | 54.1 | 96.4 | 121.1 | 64.9 | 109.4 | 656 |
| flex -Cfe | 120.3 | 64.1 | 108.8 | 131.3 | 74.7 | 121.0 | 88 |
| flex -Ce | 172.1 | 126.7 | 169.2 | 183.6 | 136.3 | 181.5 | 19 |
| flex -Cem | 175.0 | 127.3 | 175.8 | 185.1 | 137.9 | 183.2 | 19 |
| flex C++ -Cf | 111.3 | 54.4 | 103.5 | 126.8 | 68.9 | 118.6 | 478 |
| flex C++ -Cfe | 125.6 | 67.0 | 115.5 | 139.8 | 81.0 | 130.5 | 98 |
| flex C++ -Cem | 174.7 | 129.5 | 173.7 | 190.0 | 144.6 | 188.9 | 30 |
| flexc++ |  |  |  | 2096.9 | 650.9 | 2358.9 | 249 |
| RE/flex | 286.4 | 83.2 | 325.2 | 288.9 | 90.6 | 335.0 | 325 |
| RE/flex --full | 286.1 | 84.2 | 326.4 | 295.3 | 90.3 | 338.5 | 346 |
| RE/flex --fast | 223.3 | 51.6 | 261.5 | 235.7 | 57.7 | 267.6 | 348 |
| re2c | 73.8 | 14.8 | 88.8 | 102.7 | 37.8 | 117.6 | 134 |

### Real files, 2027-01-01

The time of one pass in ms on the same computer, from memory (flexc++ from a file), with
`--distinct-actions`. The median run was 1 to 2% slower than the fastest on average, and 4% at most. The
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
| cookcc-cpp full | 12.8 | 36.3 | 29.4 | 2.5 |
| cookcc-cpp ecs | 12.1 | 35.4 | 28.0 | 2.7 |
| cookcc-cpp compressed | 23.4 | 59.9 | 52.9 | 6.4 |
| cookcc-cpp full long_tokens | 8.5 | 28.9 | 19.7 | 2.1 |
| cookcc-cpp ecs long_tokens | 8.9 | 28.9 | 20.3 | 2.1 |
| cookcc-cpp compressed long_tokens | 14.1 | 43.8 | 32.3 | 4.7 |
| flex -Cf | 13.4 | 36.9 | 31.2 | 3.1 |
| flex -CF | 15.5 | 41.2 | 36.3 | 3.4 |
| flex -Cfe | 16.0 | 43.1 | 37.5 | 3.6 |
| flex -Ce | 27.8 | 68.3 | 63.7 | 6.0 |
| flex -Cem | 29.3 | 72.5 | 67.1 | 6.7 |
| flex C++ -Cf | 17.9 | 38.2 | 35.3 | 3.3 |
| flex C++ -Cfe | 21.7 | 44.3 | 42.1 | 4.0 |
| flex C++ -Cem | 39.0 | 72.9 | 75.2 | 6.6 |
| flexc++ | 294.0 | 998.1 | 607.3 | 159.2 |
| RE/flex | 34.7 | 92.0 | 73.8 | 10.3 |
| RE/flex --full | 34.6 | 90.9 | 73.5 | 9.9 |
| RE/flex --fast | 16.8 | 55.0 | 38.3 | 5.7 |
| re2c | 7.4 | 23.4 | 16.5 | 1.4 |

gcc 15:

| Lexer | c | cpp | java | json |
|---|---|---|---|---|
| cookcc-cpp full | 13.3 | 37.2 | 30.5 | 2.6 |
| cookcc-cpp ecs | 13.2 | 37.3 | 30.0 | 2.8 |
| cookcc-cpp compressed | 26.6 | 65.8 | 61.1 | 6.9 |
| cookcc-cpp full long_tokens | 8.6 | 29.3 | 19.8 | 2.0 |
| cookcc-cpp ecs long_tokens | 9.3 | 30.0 | 21.0 | 2.2 |
| cookcc-cpp compressed long_tokens | 15.5 | 47.0 | 35.6 | 5.0 |
| flex -Cf | 14.7 | 39.6 | 34.0 | 3.3 |
| flex -CF | 15.9 | 41.9 | 36.9 | 3.7 |
| flex -Cfe | 17.0 | 45.4 | 40.3 | 3.9 |
| flex -Ce | 30.6 | 78.3 | 69.9 | 9.5 |
| flex -Cem | 31.2 | 79.6 | 71.2 | 9.6 |
| flex C++ -Cf | 18.9 | 39.2 | 37.4 | 3.3 |
| flex C++ -Cfe | 22.0 | 45.7 | 44.3 | 4.0 |
| flex C++ -Cem | 40.7 | 72.5 | 77.3 | 6.7 |
| flexc++ | 301.0 | 1011.5 | 621.9 | 164.0 |
| RE/flex | 33.1 | 92.9 | 74.4 | 9.8 |
| RE/flex --full | 32.8 | 92.0 | 74.7 | 9.7 |
| RE/flex --fast | 14.4 | 52.2 | 33.4 | 5.1 |
| re2c | 5.8 | 17.2 | 13.2 | 1.2 |

MSVC 19.52:

| Lexer | c | cpp | java | json |
|---|---|---|---|---|
| cookcc-cpp full | 13.1 | 36.4 | 29.8 | 2.5 |
| cookcc-cpp ecs | 12.3 | 35.2 | 28.0 | 2.6 |
| cookcc-cpp compressed | 25.0 | 61.4 | 56.8 | 6.4 |
| cookcc-cpp full long_tokens | 8.8 | 28.8 | 19.7 | 1.9 |
| cookcc-cpp ecs long_tokens | 9.3 | 29.6 | 20.6 | 2.2 |
| cookcc-cpp compressed long_tokens | 16.1 | 46.4 | 36.6 | 5.1 |
| flex -Cf | 14.4 | 38.5 | 33.5 | 3.2 |
| flex -CF | 14.5 | 38.8 | 33.7 | 3.3 |
| flex -Cfe | 16.9 | 44.3 | 39.3 | 3.7 |
| flex -Ce | 30.1 | 73.7 | 69.9 | 6.9 |
| flex -Cem | 30.7 | 74.9 | 70.9 | 7.1 |
| flex C++ -Cf | 19.6 | 40.2 | 38.2 | 3.3 |
| flex C++ -Cfe | 22.9 | 46.6 | 45.3 | 3.8 |
| flex C++ -Cem | 41.8 | 75.6 | 79.7 | 7.0 |
| flexc++ | 247.9 | 739.6 | 536.7 | 113.1 |
| RE/flex | 37.6 | 102.6 | 81.1 | 11.8 |
| RE/flex --full | 38.2 | 103.7 | 81.3 | 11.9 |
| RE/flex --fast | 22.6 | 74.7 | 46.3 | 7.0 |
| re2c | 8.2 | 24.1 | 17.3 | 1.4 |

### The length of a token and `--long-tokens`, 2027-01-01

The change of the speed with `--long-tokens`, on the same computer, for texts of `lengths.py` in memory, with
`--distinct-actions`. The columns are the average length. The length varies by up to a quarter around it, and a
space follows each name or string. The times are in `results/wsl-lengths.json` and
`results/windows-lengths.json`.

| Compiler | Text | Table | 4 | 6 | 8 | 12 | 16 | 24 | 32 | 64 |
|---|---|---|---|---|---|---|---|---|---|---|
| clang 22 | names | `full` | -2% | -3% | +11% | +40% | +58% | +98% | +132% | +232% |
| clang 22 | names | `ecs` | -1% | +8% | +22% | +39% | +52% | +77% | +94% | +150% |
| clang 22 | names | `compressed` | 0% | +12% | +29% | +55% | +69% | +97% | +119% | +182% |
| clang 22 | strings | `full` | -3% | +10% | +15% | +39% | +69% | +97% | +136% | +233% |
| clang 22 | strings | `ecs` | +1% | +26% | +36% | +46% | +59% | +82% | +100% | +156% |
| clang 22 | strings | `compressed` | -5% | +7% | +27% | +60% | +78% | +111% | +129% | +182% |
| gcc 15 | names | `full` | 0% | -4% | +13% | +37% | +53% | +95% | +132% | +232% |
| gcc 15 | names | `ecs` | -2% | +9% | +25% | +42% | +55% | +80% | +107% | +168% |
| gcc 15 | names | `compressed` | -4% | +4% | +30% | +68% | +90% | +119% | +148% | +217% |
| gcc 15 | strings | `full` | +2% | +6% | +18% | +42% | +68% | +103% | +144% | +243% |
| gcc 15 | strings | `ecs` | -1% | +26% | +33% | +46% | +62% | +87% | +112% | +171% |
| gcc 15 | strings | `compressed` | -3% | +2% | +30% | +68% | +89% | +126% | +156% | +215% |
| MSVC 19.52 | names | `full` | -2% | -3% | +14% | +36% | +55% | +91% | +127% | +211% |
| MSVC 19.52 | names | `ecs` | 0% | -4% | +25% | +36% | +52% | +73% | +88% | +145% |
| MSVC 19.52 | names | `compressed` | -1% | +10% | +28% | +52% | +62% | +81% | +89% | +131% |
| MSVC 19.52 | strings | `full` | 0% | +10% | +20% | +38% | +59% | +93% | +129% | +217% |
| MSVC 19.52 | strings | `ecs` | -2% | +21% | +29% | +41% | +54% | +79% | +100% | +152% |
| MSVC 19.52 | strings | `compressed` | -5% | +5% | +26% | +55% | +72% | +87% | +102% | +139% |

### Results on a Mac, 2027-01-01

The same lexers, without RE/flex, on an Apple M6 with macOS 27.3 and Apple clang 21.0.0, `-O2`. The median
run was 2% slower than the fastest on average, and 5% at most.

The time of one pass in ms, for the same texts of 34 MB. `--distinct-actions`:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 94.9 | 37.1 | 67.3 | 97.5 | 41.4 | 72.9 | 911 |
| cookcc-cpp ecs | 92.7 | 31.8 | 67.9 | 97.6 | 36.1 | 74.6 | 83 |
| cookcc-cpp compressed | 135.2 | 79.2 | 100.3 | 139.9 | 84.5 | 104.6 | 14 |
| cookcc-cpp full long_tokens | 85.6 | 9.6 | 62.8 | 90.4 | 13.5 | 67.8 | 911 |
| cookcc-cpp ecs long_tokens | 89.9 | 11.5 | 66.1 | 96.1 | 15.5 | 71.9 | 83 |
| cookcc-cpp compressed long_tokens | 126.0 | 33.9 | 96.3 | 130.7 | 38.6 | 100.9 | 15 |
| flex -Cf | 92.5 | 47.2 | 74.8 | 94.9 | 50.7 | 78.5 | 467 |
| flex -CF | 95.4 | 48.8 | 74.2 | 98.1 | 51.4 | 79.2 | 655 |
| flex -Cfe | 102.9 | 53.7 | 80.8 | 105.1 | 56.7 | 84.4 | 87 |
| flex -Ce | 151.5 | 113.4 | 119.9 | 154.8 | 119.2 | 124.6 | 19 |
| flex -Cem | 143.6 | 104.8 | 120.8 | 145.7 | 108.2 | 121.7 | 19 |
| flex C++ -Cf | 92.2 | 47.8 | 74.5 | 96.7 | 51.6 | 80.0 | 471 |
| flex C++ -Cfe | 101.8 | 54.2 | 80.6 | 108.2 | 58.0 | 85.0 | 91 |
| flex C++ -Cem | 144.4 | 106.1 | 121.7 | 148.8 | 109.7 | 128.3 | 23 |
| flexc++ |  |  |  | 4508.0 | 458.2 | 5227.1 | 237 |
| re2c | 45.5 | 10.5 | 51.2 | 59.5 | 15.0 | 66.6 | 98 |

Actions that only return:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 87.2 | 37.4 | 56.7 | 90.1 | 41.5 | 60.5 | 909 |
| cookcc-cpp ecs | 84.9 | 32.2 | 55.6 | 92.0 | 36.2 | 61.0 | 81 |
| cookcc-cpp compressed | 128.6 | 80.5 | 100.2 | 133.4 | 84.2 | 100.5 | 13 |
| cookcc-cpp full long_tokens | 80.1 | 9.6 | 50.0 | 85.0 | 14.0 | 54.7 | 909 |
| cookcc-cpp ecs long_tokens | 88.1 | 11.7 | 56.8 | 89.5 | 15.7 | 59.8 | 81 |
| cookcc-cpp compressed long_tokens | 121.1 | 33.8 | 93.6 | 128.2 | 38.6 | 98.4 | 13 |
| flex -Cf | 80.7 | 47.1 | 64.6 | 86.2 | 48.3 | 66.2 | 465 |
| flex -CF | 85.5 | 45.9 | 64.8 | 89.5 | 50.1 | 67.9 | 653 |
| flex -Cfe | 92.6 | 53.4 | 69.5 | 97.5 | 55.2 | 72.8 | 85 |
| flex -Ce | 143.0 | 110.2 | 115.9 | 146.7 | 116.5 | 122.5 | 17 |
| flex -Cem | 137.4 | 104.2 | 112.3 | 139.7 | 107.8 | 117.4 | 16 |
| flex C++ -Cf | 81.3 | 47.4 | 61.8 | 86.6 | 49.2 | 66.0 | 469 |
| flex C++ -Cfe | 91.7 | 59.2 | 73.1 | 96.5 | 56.6 | 72.8 | 88 |
| flex C++ -Cem | 136.6 | 105.3 | 113.3 | 143.4 | 109.5 | 119.8 | 20 |
| flexc++ |  |  |  | 4407.4 | 460.9 | 5244.8 | 234 |
| re2c | 46.6 | 10.5 | 52.1 | 60.0 | 15.2 | 65.1 | 101 |

### Real files on a Mac, 2027-01-01

The same lexers as in [Real files](#real-files-2027-01-01), without RE/flex, on that Mac. The time of one
pass in ms from memory (flexc++ from a file), with `--distinct-actions`. The median run was 1%
slower than the fastest on average, and 4% at most. The times, also from files, are in
`results/mac-source.json` and `results/mac-json.json`.

| Text | MB | Tokens |
|---|---|---|
| c: `usr/include` of the macOS 27.3 SDK, without C++ | 16.8 | 2030487 |
| cpp: headers of libc++ in that SDK | 12.2 | 2445921 |
| java: `java.base` of JDK 27 | 16.8 | 1755415 |
| json: files of macOS and Apple's developer tools | 16.8 | 925917 |

The JSON text has 120 files, and the last one is cut. Another one was left out, as it contains NUL bytes.
More than half of the text is one file, `MediaEntitiesSubgraph.json`, and 94% of that file is in strings of 16 to
68 KB. flex starts a token again each time it fills its buffer, so it is much slower with such strings if it
reads a file, or copies the text as its C++ class does. In a small test with strings of 50 KB, flex `-Cf` took
26 ms for 16 MB in memory and 111 ms from a file, and with strings of 50 chars 28 and 29 ms.

| Lexer | c | cpp | java | json |
|---|---|---|---|---|
| cookcc-cpp full | 26.1 | 21.6 | 27.8 | 10.8 |
| cookcc-cpp ecs | 24.4 | 21.3 | 25.7 | 10.8 |
| cookcc-cpp compressed | 46.0 | 34.9 | 45.1 | 20.4 |
| cookcc-cpp full long_tokens | 14.9 | 16.5 | 15.7 | 6.3 |
| cookcc-cpp ecs long_tokens | 15.9 | 17.4 | 16.8 | 7.3 |
| cookcc-cpp compressed long_tokens | 28.4 | 27.6 | 28.5 | 20.0 |
| flex -Cf | 28.9 | 24.3 | 30.2 | 24.4 |
| flex -CF | 29.7 | 24.0 | 30.9 | 25.1 |
| flex -Cfe | 32.6 | 27.2 | 34.1 | 27.8 |
| flex -Ce | 58.4 | 43.4 | 57.2 | 24.0 |
| flex -Cem | 57.9 | 44.7 | 58.6 | 51.3 |
| flex C++ -Cf | 30.3 | 30.5 | 33.4 | 57.2 |
| flex C++ -Cfe | 34.0 | 34.2 | 37.4 | 42.7 |
| flex C++ -Cem | 60.6 | 57.0 | 64.5 | 115.2 |
| flexc++ | 912.0 | 1051.0 | 795.6 | 463.3 |
| re2c | 11.2 | 11.1 | 11.7 | 7.8 |
