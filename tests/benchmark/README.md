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

`--json` saves the time of every pass. `generators/charts.py` draws the charts of the performance page
from those files:

```sh
generators/charts.py ../../docs_src/reference/performance results/wsl-distinct.json \
    results/wsl-plain.json results/windows-distinct.json results/windows-plain.json
generators/charts.py ../../docs_src/reference/performance/mac results/mac-distinct.json \
    results/mac-plain.json
```

### Results, 2026-12-20

MB/s on an Intel Core Ultra 9 275HX, `-O2` or `/O2`, the fastest of 7 runs of 2 passes, with clang and gcc
in WSL and with MSVC on Windows. `short` and `long` are 34 MB of SQL with short and with long tokens, and
`corpus` is 34 MB of Python, Markdown and Java text. KB is what the lexer adds to the program. flex 2.6.4,
flexc++ 2.17.01, RE/flex 6.5.0, re2c 4.4. flexc++ reads only streams. [results](results) has all times. The
performance page of the user guide,
[docs_src/reference/performance.rst](../../docs_src/reference/performance.rst), explains the results.

The lexers with `long_tokens` were generated with `--long-tokens`.

The median run was 1 to 2% slower than the fastest on average, and 5% at most.

`--distinct-actions`, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 296 | 709 | 340 | 290 | 663 | 328 | 913 |
| cookcc-cpp ecs | 284 | 692 | 328 | 277 | 662 | 316 | 85 |
| cookcc-cpp compressed | 201 | 324 | 215 | 196 | 313 | 205 | 16 |
| cookcc-cpp full long_tokens | 290 | 2571 | 293 | 285 | 2101 | 290 | 913 |
| cookcc-cpp ecs long_tokens | 297 | 2135 | 334 | 287 | 1803 | 324 | 85 |
| cookcc-cpp compressed long_tokens | 205 | 868 | 212 | 202 | 813 | 206 | 17 |
| flex -Cf | 309 | 680 | 335 | 308 | 631 | 325 | 470 |
| flex -CF | 291 | 560 | 321 | 286 | 519 | 304 | 657 |
| flex -Cfe | 282 | 536 | 301 | 274 | 508 | 294 | 89 |
| flex -Ce | 201 | 291 | 208 | 198 | 280 | 202 | 21 |
| flex -Cem | 194 | 279 | 193 | 192 | 269 | 189 | 21 |
| flex C++ -Cf | 299 | 647 | 318 | 301 | 622 | 315 | 475 |
| flex C++ -Cfe | 273 | 527 | 293 | 271 | 508 | 282 | 95 |
| flex C++ -Cem | 195 | 269 | 196 | 191 | 270 | 192 | 27 |
| flexc++ |  |  |  | 9 | 87 | 8 | 244 |
| RE/flex | 135 | 464 | 113 | 133 | 444 | 111 | 337 |
| RE/flex --full | 136 | 465 | 114 | 135 | 442 | 111 | 359 |
| RE/flex --fast | 179 | 810 | 166 | 177 | 726 | 165 | 384 |
| re2c | 490 | 2142 | 408 | 434 | 1743 | 357 | 228 |

`--distinct-actions`, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 301 | 713 | 353 | 298 | 677 | 343 | 916 |
| cookcc-cpp ecs | 287 | 708 | 338 | 283 | 661 | 330 | 88 |
| cookcc-cpp compressed | 208 | 288 | 213 | 206 | 281 | 209 | 20 |
| cookcc-cpp full long_tokens | 303 | 2429 | 343 | 298 | 2041 | 332 | 916 |
| cookcc-cpp ecs long_tokens | 286 | 2006 | 333 | 279 | 1789 | 321 | 89 |
| cookcc-cpp compressed long_tokens | 209 | 811 | 214 | 200 | 748 | 206 | 21 |
| flex -Cf | 307 | 624 | 340 | 300 | 585 | 331 | 468 |
| flex -CF | 274 | 535 | 322 | 269 | 506 | 309 | 655 |
| flex -Cfe | 273 | 512 | 301 | 269 | 482 | 294 | 88 |
| flex -Ce | 168 | 286 | 168 | 167 | 274 | 166 | 20 |
| flex -Cem | 169 | 282 | 166 | 165 | 268 | 164 | 19 |
| flex C++ -Cf | 306 | 601 | 324 | 301 | 588 | 329 | 477 |
| flex C++ -Cfe | 271 | 490 | 297 | 267 | 484 | 293 | 97 |
| flex C++ -Cem | 202 | 266 | 203 | 198 | 262 | 201 | 29 |
| flexc++ |  |  |  | 9 | 85 | 8 | 252 |
| RE/flex | 149 | 394 | 118 | 146 | 381 | 117 | 368 |
| RE/flex --full | 150 | 398 | 119 | 149 | 382 | 117 | 389 |
| RE/flex --fast | 203 | 799 | 185 | 201 | 796 | 184 | 459 |
| re2c | 261 | 1420 | 229 | 391 | 1124 | 347 | 133 |

`--distinct-actions`, MSVC 19.52, on Windows:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 297 | 735 | 340 | 261 | 563 | 292 | 914 |
| cookcc-cpp ecs | 287 | 732 | 329 | 254 | 561 | 287 | 86 |
| cookcc-cpp compressed | 205 | 282 | 210 | 188 | 250 | 192 | 18 |
| cookcc-cpp full long_tokens | 304 | 2642 | 345 | 268 | 1254 | 296 | 914 |
| cookcc-cpp ecs long_tokens | 290 | 2194 | 335 | 258 | 1126 | 290 | 87 |
| cookcc-cpp compressed long_tokens | 219 | 717 | 223 | 199 | 550 | 203 | 18 |
| flex -Cf | 312 | 635 | 345 | 283 | 529 | 308 | 470 |
| flex -CF | 305 | 624 | 348 | 278 | 524 | 310 | 658 |
| flex -Cfe | 281 | 527 | 314 | 257 | 452 | 284 | 90 |
| flex -Ce | 196 | 268 | 200 | 183 | 245 | 187 | 22 |
| flex -Cem | 192 | 266 | 193 | 182 | 244 | 184 | 22 |
| flex C++ -Cf | 299 | 610 | 325 | 266 | 489 | 283 | 481 |
| flex C++ -Cfe | 269 | 502 | 293 | 240 | 416 | 260 | 100 |
| flex C++ -Cem | 194 | 259 | 193 | 178 | 232 | 178 | 32 |
| flexc++ |  |  |  | 16 | 51 | 15 | 252 |
| RE/flex | 122 | 407 | 105 | 119 | 377 | 102 | 328 |
| RE/flex --full | 121 | 416 | 105 | 117 | 378 | 102 | 348 |
| RE/flex --fast | 152 | 655 | 130 | 146 | 590 | 127 | 351 |
| re2c | 460 | 2293 | 381 | 330 | 905 | 280 | 150 |

Actions that only return, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 344 | 704 | 378 | 329 | 681 | 371 | 910 |
| cookcc-cpp ecs | 322 | 692 | 371 | 315 | 680 | 358 | 83 |
| cookcc-cpp compressed | 215 | 324 | 227 | 205 | 322 | 216 | 14 |
| cookcc-cpp full long_tokens | 324 | 2591 | 345 | 316 | 2146 | 335 | 911 |
| cookcc-cpp ecs long_tokens | 336 | 2161 | 376 | 323 | 1912 | 367 | 83 |
| cookcc-cpp compressed long_tokens | 220 | 876 | 223 | 216 | 827 | 220 | 15 |
| flex -Cf | 366 | 678 | 385 | 357 | 635 | 375 | 466 |
| flex -CF | 340 | 562 | 362 | 327 | 525 | 343 | 654 |
| flex -Cfe | 320 | 550 | 343 | 310 | 509 | 325 | 86 |
| flex -Ce | 214 | 291 | 228 | 205 | 287 | 220 | 18 |
| flex -Cem | 206 | 279 | 209 | 200 | 271 | 205 | 18 |
| flex C++ -Cf | 360 | 650 | 376 | 352 | 646 | 370 | 472 |
| flex C++ -Cfe | 321 | 524 | 337 | 315 | 507 | 334 | 92 |
| flex C++ -Cem | 209 | 275 | 216 | 204 | 270 | 207 | 23 |
| flexc++ |  |  |  | 9 | 85 | 8 | 242 |
| RE/flex | 137 | 466 | 114 | 132 | 440 | 110 | 337 |
| RE/flex --full | 136 | 465 | 114 | 133 | 450 | 113 | 359 |
| RE/flex --fast | 183 | 828 | 169 | 178 | 744 | 164 | 384 |
| re2c | 492 | 2039 | 413 | 430 | 1821 | 344 | 237 |

Actions that only return, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 331 | 614 | 370 | 325 | 605 | 363 | 914 |
| cookcc-cpp ecs | 311 | 618 | 353 | 304 | 588 | 345 | 86 |
| cookcc-cpp compressed | 215 | 279 | 219 | 214 | 275 | 216 | 18 |
| cookcc-cpp full long_tokens | 330 | 2422 | 379 | 324 | 2061 | 367 | 914 |
| cookcc-cpp ecs long_tokens | 315 | 2010 | 364 | 306 | 1757 | 350 | 87 |
| cookcc-cpp compressed long_tokens | 217 | 802 | 214 | 208 | 754 | 208 | 19 |
| flex -Cf | 342 | 633 | 377 | 334 | 574 | 365 | 467 |
| flex -CF | 307 | 533 | 351 | 295 | 490 | 337 | 655 |
| flex -Cfe | 310 | 504 | 332 | 301 | 471 | 319 | 87 |
| flex -Ce | 169 | 279 | 173 | 167 | 270 | 169 | 19 |
| flex -Cem | 171 | 279 | 173 | 169 | 263 | 167 | 18 |
| flex C++ -Cf | 350 | 585 | 383 | 347 | 575 | 377 | 476 |
| flex C++ -Cfe | 310 | 484 | 338 | 305 | 465 | 334 | 96 |
| flex C++ -Cem | 211 | 261 | 214 | 208 | 259 | 212 | 28 |
| flexc++ |  |  |  | 9 | 84 | 8 | 250 |
| RE/flex | 148 | 398 | 118 | 144 | 369 | 115 | 368 |
| RE/flex --full | 149 | 401 | 118 | 145 | 379 | 116 | 389 |
| RE/flex --fast | 203 | 811 | 185 | 203 | 781 | 182 | 459 |
| re2c | 261 | 1495 | 229 | 367 | 1118 | 338 | 138 |

Actions that only return, MSVC 19.52, on Windows:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 342 | 737 | 372 | 294 | 566 | 317 | 910 |
| cookcc-cpp ecs | 324 | 727 | 361 | 282 | 559 | 310 | 82 |
| cookcc-cpp compressed | 211 | 281 | 213 | 192 | 250 | 196 | 14 |
| cookcc-cpp full long_tokens | 344 | 2639 | 385 | 298 | 1222 | 327 | 910 |
| cookcc-cpp ecs long_tokens | 322 | 2154 | 367 | 282 | 1125 | 317 | 82 |
| cookcc-cpp compressed long_tokens | 226 | 717 | 226 | 205 | 549 | 206 | 14 |
| flex -Cf | 314 | 638 | 345 | 283 | 529 | 310 | 468 |
| flex -CF | 306 | 625 | 344 | 277 | 521 | 308 | 656 |
| flex -Cfe | 281 | 528 | 309 | 256 | 452 | 280 | 88 |
| flex -Ce | 196 | 268 | 199 | 183 | 243 | 186 | 19 |
| flex -Cem | 192 | 263 | 192 | 182 | 242 | 184 | 19 |
| flex C++ -Cf | 301 | 610 | 323 | 264 | 486 | 283 | 478 |
| flex C++ -Cfe | 269 | 504 | 293 | 239 | 411 | 261 | 98 |
| flex C++ -Cem | 193 | 259 | 194 | 177 | 232 | 178 | 30 |
| flexc++ |  |  |  | 17 | 52 | 15 | 249 |
| RE/flex | 120 | 411 | 103 | 117 | 380 | 101 | 325 |
| RE/flex --full | 119 | 410 | 103 | 115 | 372 | 101 | 346 |
| RE/flex --fast | 152 | 657 | 131 | 145 | 589 | 127 | 348 |
| re2c | 459 | 2232 | 380 | 330 | 961 | 282 | 134 |

### Real files, 2026-12-20

MB/s on the same computer, from memory (flexc++ from a file), with `--distinct-actions`. The median run was 1 to
2% slower than the fastest on average, and 7% at most. The times, also from files, are in
`results/wsl-source.json`, `results/wsl-json.json`, `results/windows-source.json` and
`results/windows-json.json`.

| Text | MB | Tokens | Tokens of 8 chars or more | Chars in those |
|---|---|---|---|---|
| c: Linux 6.18 headers | 7.2 | 866851 | 17% | 80% |
| cpp: headers of libstdc++ 15 and LLVM 22 | 16.8 | 3059104 | 17% | 67% |
| java: `java.base` of JDK 17 | 16.8 | 1762383 | 18% | 83% |
| json: iso-codes and .NET SDK 10 | 2.4 | 498908 | 15% | 48% |

clang 22:

| Lexer | c | cpp | java | json |
|---|---|---|---|---|
| cookcc-cpp full | 579 | 471 | 576 | 857 |
| cookcc-cpp ecs | 555 | 453 | 562 | 816 |
| cookcc-cpp compressed | 304 | 274 | 305 | 361 |
| cookcc-cpp full long_tokens | 768 | 531 | 793 | 788 |
| cookcc-cpp ecs long_tokens | 763 | 544 | 792 | 956 |
| cookcc-cpp compressed long_tokens | 466 | 348 | 485 | 464 |
| flex -Cf | 540 | 456 | 545 | 789 |
| flex -CF | 461 | 412 | 468 | 699 |
| flex -Cfe | 454 | 391 | 451 | 674 |
| flex -Ce | 257 | 248 | 266 | 412 |
| flex -Cem | 248 | 234 | 253 | 360 |
| flex C++ -Cf | 402 | 443 | 479 | 715 |
| flex C++ -Cfe | 330 | 380 | 399 | 612 |
| flex C++ -Cem | 184 | 235 | 226 | 374 |
| flexc++ | 23 | 16 | 26 | 14 |
| RE/flex | 209 | 184 | 229 | 234 |
| RE/flex --full | 210 | 186 | 230 | 241 |
| RE/flex --fast | 428 | 304 | 441 | 420 |
| re2c | 969 | 713 | 1037 | 1790 |

gcc 15:

| Lexer | c | cpp | java | json |
|---|---|---|---|---|
| cookcc-cpp full | 577 | 473 | 581 | 879 |
| cookcc-cpp ecs | 550 | 454 | 556 | 832 |
| cookcc-cpp compressed | 271 | 259 | 275 | 340 |
| cookcc-cpp full long_tokens | 811 | 571 | 832 | 1086 |
| cookcc-cpp ecs long_tokens | 737 | 534 | 766 | 1014 |
| cookcc-cpp compressed long_tokens | 446 | 337 | 448 | 460 |
| flex -Cf | 495 | 427 | 494 | 736 |
| flex -CF | 457 | 401 | 456 | 654 |
| flex -Cfe | 417 | 378 | 422 | 610 |
| flex -Ce | 237 | 219 | 243 | 248 |
| flex -Cem | 231 | 213 | 238 | 254 |
| flex C++ -Cf | 384 | 432 | 453 | 725 |
| flex C++ -Cfe | 328 | 372 | 382 | 596 |
| flex C++ -Cem | 177 | 234 | 218 | 362 |
| flexc++ | 23 | 16 | 26 | 14 |
| RE/flex | 218 | 181 | 225 | 251 |
| RE/flex --full | 218 | 183 | 225 | 246 |
| RE/flex --fast | 502 | 326 | 508 | 483 |
| re2c | 1265 | 993 | 1279 | 1971 |

MSVC 19.52:

| Lexer | c | cpp | java | json |
|---|---|---|---|---|
| cookcc-cpp full | 556 | 461 | 568 | 840 |
| cookcc-cpp ecs | 535 | 446 | 551 | 801 |
| cookcc-cpp compressed | 263 | 251 | 269 | 330 |
| cookcc-cpp full long_tokens | 795 | 570 | 834 | 1109 |
| cookcc-cpp ecs long_tokens | 735 | 540 | 770 | 1033 |
| cookcc-cpp compressed long_tokens | 422 | 343 | 438 | 428 |
| flex -Cf | 506 | 440 | 496 | 748 |
| flex -CF | 503 | 434 | 507 | 732 |
| flex -Cfe | 432 | 381 | 434 | 648 |
| flex -Ce | 238 | 233 | 243 | 354 |
| flex -Cem | 235 | 224 | 241 | 349 |
| flex C++ -Cf | 369 | 419 | 442 | 733 |
| flex C++ -Cfe | 315 | 363 | 371 | 644 |
| flex C++ -Cem | 172 | 225 | 213 | 351 |
| flexc++ | 30 | 23 | 32 | 22 |
| RE/flex | 193 | 165 | 209 | 206 |
| RE/flex --full | 191 | 164 | 208 | 205 |
| RE/flex --fast | 321 | 228 | 367 | 347 |
| re2c | 901 | 706 | 996 | 1749 |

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

`--distinct-actions`:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 370 | 774 | 497 | 352 | 708 | 459 | 911 |
| cookcc-cpp ecs | 370 | 901 | 500 | 351 | 794 | 455 | 83 |
| cookcc-cpp compressed | 240 | 393 | 310 | 234 | 378 | 299 | 14 |
| cookcc-cpp full long_tokens | 352 | 3084 | 441 | 340 | 2260 | 416 | 911 |
| cookcc-cpp ecs long_tokens | 349 | 2697 | 425 | 338 | 2052 | 400 | 83 |
| cookcc-cpp compressed long_tokens | 241 | 947 | 301 | 233 | 840 | 286 | 15 |
| flex -Cf | 364 | 710 | 452 | 352 | 663 | 429 | 467 |
| flex -CF | 352 | 687 | 448 | 336 | 654 | 424 | 655 |
| flex -Cfe | 328 | 624 | 414 | 317 | 593 | 395 | 87 |
| flex -Ce | 221 | 296 | 280 | 217 | 282 | 269 | 19 |
| flex -Cem | 233 | 320 | 284 | 231 | 310 | 271 | 19 |
| flex C++ -Cf | 364 | 702 | 447 | 342 | 651 | 417 | 471 |
| flex C++ -Cfe | 326 | 619 | 418 | 308 | 578 | 395 | 91 |
| flex C++ -Cem | 232 | 316 | 272 | 224 | 306 | 259 | 23 |
| flexc++ |  |  |  | 8 | 75 | 7 | 237 |
| re2c | 743 | 3189 | 651 | 598 | 2328 | 549 | 102 |

Actions that only return:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 405 | 866 | 604 | 379 | 785 | 548 | 909 |
| cookcc-cpp ecs | 398 | 1011 | 593 | 381 | 884 | 548 | 81 |
| cookcc-cpp compressed | 250 | 381 | 312 | 242 | 364 | 302 | 12 |
| cookcc-cpp full long_tokens | 386 | 3074 | 520 | 369 | 2228 | 452 | 909 |
| cookcc-cpp ecs long_tokens | 375 | 2649 | 493 | 359 | 1965 | 466 | 82 |
| cookcc-cpp compressed long_tokens | 252 | 926 | 307 | 246 | 824 | 289 | 13 |
| flex -Cf | 415 | 712 | 536 | 390 | 694 | 519 | 465 |
| flex -CF | 394 | 729 | 524 | 373 | 671 | 503 | 653 |
| flex -Cfe | 361 | 627 | 469 | 344 | 606 | 463 | 85 |
| flex -Ce | 235 | 304 | 288 | 229 | 289 | 275 | 17 |
| flex -Cem | 245 | 322 | 303 | 241 | 312 | 287 | 16 |
| flex C++ -Cf | 411 | 709 | 542 | 384 | 680 | 508 | 469 |
| flex C++ -Cfe | 368 | 566 | 468 | 347 | 594 | 457 | 88 |
| flex C++ -Cem | 246 | 319 | 296 | 233 | 307 | 285 | 20 |
| flexc++ |  |  |  | 8 | 75 | 7 | 234 |
| re2c | 715 | 3175 | 643 | 589 | 2632 | 532 | 106 |

### Real files on a Mac, 2026-12-20

The same lexers as in [Real files](#real-files-2026-12-20), without RE/flex, on that Mac. MB/s from memory
(flexc++ from a file), with `--distinct-actions`. The median run was 1% slower than the fastest on average,
and 4% at most. The times, also from files, are in `results/mac-source.json` and `results/mac-json.json`.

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
| cookcc-cpp full | 644 | 566 | 609 | 1004 |
| cookcc-cpp ecs | 698 | 583 | 666 | 1128 |
| cookcc-cpp compressed | 321 | 319 | 324 | 637 |
| cookcc-cpp full long_tokens | 962 | 640 | 947 | 1622 |
| cookcc-cpp ecs long_tokens | 927 | 625 | 902 | 1586 |
| cookcc-cpp compressed long_tokens | 546 | 402 | 549 | 680 |
| flex -Cf | 582 | 502 | 555 | 727 |
| flex -CF | 566 | 505 | 542 | 709 |
| flex -Cfe | 513 | 448 | 491 | 640 |
| flex -Ce | 287 | 282 | 294 | 551 |
| flex -Cem | 290 | 273 | 286 | 349 |
| flex C++ -Cf | 553 | 400 | 503 | 400 |
| flex C++ -Cfe | 493 | 357 | 448 | 476 |
| flex C++ -Cem | 277 | 214 | 260 | 196 |
| flexc++ | 19 | 12 | 22 | 25 |
| re2c | 1495 | 1086 | 1436 | 2076 |
