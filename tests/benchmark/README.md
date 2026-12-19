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

With `--distinct-actions`, each action has a piece of code of its own. Without it, the actions only return
their token, and compilers turn the action `switch` of some lexers into a table lookup, which makes them
faster than they are in most programs. `compare.py --help` lists the other options. A run takes about ten
minutes.

### Results, 2026-12-19

MB/s on an Intel Core Ultra 9 275HX in WSL, `-O2`, the fastest of 7 runs of 2 passes. `short` and `long`
are 34 MB of SQL with short and with long tokens, and `corpus` is 34 MB of Python, Markdown and Java text.
KB is what the lexer adds to the program. flex 2.6.4, flexc++ 2.17.01, RE/flex 6.5.0, re2c 4.4. flexc++
reads only streams. The performance page of the user guide,
[docs_src/reference/performance.rst](../../docs_src/reference/performance.rst), explains the results.

How much slower the median run was than the fastest, on average and at most:

| | clang | gcc |
|---|---|---|
| `--distinct-actions` | 1.6%, 4.8% | 6.7%, 20.7% |
| Actions that only return | 2.5%, 5.3% | 2.4%, 10.6% |

`--distinct-actions`, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 268 | 602 | 277 | 256 | 572 | 261 | 913 |
| cookcc-cpp ecs | 262 | 674 | 266 | 251 | 630 | 260 | 85 |
| cookcc-cpp compressed | 179 | 317 | 183 | 180 | 312 | 183 | 16 |
| flex -Cf | 311 | 682 | 338 | 310 | 637 | 324 | 470 |
| flex -CF | 295 | 563 | 325 | 285 | 523 | 310 | 657 |
| flex -Cfe | 278 | 545 | 303 | 272 | 505 | 296 | 89 |
| flex -Ce | 202 | 294 | 208 | 199 | 276 | 201 | 21 |
| flex -Cem | 195 | 284 | 194 | 191 | 268 | 189 | 21 |
| flex C++ -Cf | 302 | 652 | 324 | 302 | 623 | 315 | 475 |
| flex C++ -Cfe | 275 | 522 | 294 | 269 | 503 | 287 | 95 |
| flex C++ -Cem | 195 | 272 | 198 | 192 | 265 | 192 | 27 |
| flexc++ |  |  |  | 9 | 87 | 8 | 244 |
| RE/flex | 135 | 468 | 113 | 132 | 440 | 111 | 337 |
| RE/flex --full | 136 | 469 | 113 | 136 | 439 | 112 | 359 |
| RE/flex --fast | 182 | 831 | 170 | 179 | 720 | 165 | 384 |
| re2c | 490 | 2142 | 407 | 433 | 1701 | 351 | 228 |

`--distinct-actions`, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 258 | 658 | 264 | 250 | 614 | 251 | 916 |
| cookcc-cpp ecs | 242 | 658 | 250 | 239 | 619 | 241 | 89 |
| cookcc-cpp compressed | 174 | 278 | 178 | 171 | 270 | 175 | 20 |
| flex -Cf | 306 | 617 | 333 | 297 | 563 | 327 | 468 |
| flex -CF | 274 | 530 | 317 | 266 | 491 | 315 | 655 |
| flex -Cfe | 271 | 513 | 299 | 265 | 480 | 292 | 88 |
| flex -Ce | 168 | 286 | 168 | 164 | 273 | 163 | 20 |
| flex -Cem | 170 | 279 | 165 | 167 | 268 | 163 | 19 |
| flex C++ -Cf | 307 | 598 | 321 | 303 | 574 | 332 | 477 |
| flex C++ -Cfe | 268 | 486 | 299 | 264 | 475 | 295 | 97 |
| flex C++ -Cem | 202 | 266 | 202 | 198 | 260 | 199 | 29 |
| flexc++ |  |  |  | 9 | 84 | 8 | 252 |
| RE/flex | 147 | 388 | 118 | 145 | 374 | 117 | 368 |
| RE/flex --full | 150 | 393 | 118 | 150 | 381 | 117 | 389 |
| RE/flex --fast | 202 | 822 | 184 | 200 | 780 | 182 | 459 |
| re2c | 258 | 1431 | 229 | 385 | 1103 | 346 | 133 |

Actions that only return, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 265 | 603 | 275 | 256 | 583 | 261 | 913 |
| cookcc-cpp ecs | 262 | 688 | 267 | 251 | 648 | 256 | 85 |
| cookcc-cpp compressed | 179 | 314 | 184 | 182 | 314 | 187 | 16 |
| flex -Cf | 365 | 683 | 384 | 353 | 634 | 377 | 466 |
| flex -CF | 337 | 565 | 361 | 328 | 532 | 348 | 654 |
| flex -Cfe | 318 | 544 | 338 | 309 | 511 | 329 | 86 |
| flex -Ce | 213 | 297 | 227 | 207 | 285 | 222 | 18 |
| flex -Cem | 207 | 287 | 209 | 202 | 268 | 205 | 18 |
| flex C++ -Cf | 358 | 666 | 375 | 354 | 638 | 369 | 472 |
| flex C++ -Cfe | 322 | 534 | 334 | 313 | 518 | 328 | 92 |
| flex C++ -Cem | 208 | 278 | 216 | 204 | 273 | 210 | 23 |
| flexc++ |  |  |  | 9 | 87 | 8 | 242 |
| RE/flex | 137 | 464 | 114 | 134 | 439 | 111 | 337 |
| RE/flex --full | 136 | 468 | 114 | 135 | 438 | 114 | 359 |
| RE/flex --fast | 181 | 811 | 168 | 179 | 745 | 167 | 384 |
| re2c | 497 | 2068 | 407 | 430 | 1721 | 343 | 237 |

Actions that only return, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 259 | 635 | 263 | 250 | 601 | 251 | 916 |
| cookcc-cpp ecs | 240 | 642 | 246 | 229 | 606 | 236 | 89 |
| cookcc-cpp compressed | 173 | 269 | 176 | 169 | 270 | 173 | 20 |
| flex -Cf | 340 | 613 | 370 | 334 | 562 | 362 | 467 |
| flex -CF | 303 | 518 | 349 | 295 | 485 | 333 | 655 |
| flex -Cfe | 306 | 492 | 321 | 297 | 463 | 320 | 87 |
| flex -Ce | 169 | 278 | 172 | 163 | 268 | 167 | 19 |
| flex -Cem | 170 | 272 | 171 | 166 | 261 | 166 | 18 |
| flex C++ -Cf | 348 | 579 | 381 | 346 | 566 | 369 | 476 |
| flex C++ -Cfe | 309 | 476 | 333 | 307 | 466 | 329 | 96 |
| flex C++ -Cem | 207 | 262 | 213 | 207 | 256 | 204 | 28 |
| flexc++ |  |  |  | 9 | 84 | 8 | 250 |
| RE/flex | 145 | 391 | 116 | 144 | 364 | 115 | 368 |
| RE/flex --full | 149 | 393 | 117 | 147 | 379 | 116 | 389 |
| RE/flex --fast | 199 | 785 | 185 | 196 | 779 | 182 | 459 |
| re2c | 254 | 1473 | 228 | 367 | 1084 | 331 | 138 |
