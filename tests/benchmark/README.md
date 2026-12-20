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
`switch` is in `yyLex ()` itself. The change of the time, from the results below and those before the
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

Without that library, delete the directories `13-reflex` to `15-reflex` first, to leave RE/flex out.

### Charts

`--json` saves the time of every pass. `generators/charts.py` draws the charts of the performance page
from those files:

```sh
generators/charts.py ../../docs_src/reference/performance results/wsl-distinct.json \
    results/wsl-plain.json results/windows-distinct.json results/windows-plain.json
generators/charts.py ../../docs_src/reference/performance/mac results/mac-distinct.json \
    results/mac-plain.json
```

The page leaves out the charts of the cost for each token and byte on the Mac.

### Results, 2026-12-19

MB/s on an Intel Core Ultra 9 275HX, `-O2` or `/O2`, the fastest of 7 runs of 2 passes, with clang and gcc
in WSL and with MSVC on Windows. `short` and `long` are 34 MB of SQL with short and with long tokens, and
`corpus` is 34 MB of Python, Markdown and Java text. KB is what the lexer adds to the program. flex 2.6.4,
flexc++ 2.17.01, RE/flex 6.5.0, re2c 4.4. flexc++ reads only streams. [results](results) has all times. The
performance page of the user guide,
[docs_src/reference/performance.rst](../../docs_src/reference/performance.rst), explains the results.

The median run was 1 to 3% slower than the fastest on average, and 12% at most.

`--distinct-actions`, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 297 | 703 | 343 | 290 | 652 | 329 | 913 |
| cookcc-cpp ecs | 284 | 695 | 326 | 277 | 644 | 313 | 85 |
| cookcc-cpp compressed | 200 | 322 | 214 | 193 | 306 | 207 | 16 |
| flex -Cf | 310 | 676 | 332 | 304 | 622 | 320 | 470 |
| flex -CF | 296 | 561 | 320 | 287 | 514 | 310 | 657 |
| flex -Cfe | 282 | 543 | 304 | 274 | 504 | 295 | 89 |
| flex -Ce | 201 | 288 | 205 | 200 | 275 | 200 | 21 |
| flex -Cem | 194 | 279 | 194 | 187 | 267 | 187 | 21 |
| flex C++ -Cf | 298 | 650 | 321 | 300 | 615 | 317 | 475 |
| flex C++ -Cfe | 274 | 518 | 290 | 269 | 500 | 285 | 95 |
| flex C++ -Cem | 196 | 272 | 195 | 192 | 266 | 193 | 27 |
| flexc++ |  |  |  | 9 | 85 | 8 | 244 |
| RE/flex | 135 | 464 | 112 | 131 | 431 | 110 | 337 |
| RE/flex --full | 135 | 465 | 114 | 134 | 433 | 112 | 359 |
| RE/flex --fast | 182 | 832 | 168 | 179 | 719 | 163 | 384 |
| re2c | 483 | 2140 | 405 | 425 | 1665 | 356 | 228 |

`--distinct-actions`, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 299 | 690 | 349 | 290 | 646 | 332 | 916 |
| cookcc-cpp ecs | 283 | 691 | 332 | 282 | 646 | 320 | 88 |
| cookcc-cpp compressed | 206 | 281 | 209 | 203 | 269 | 208 | 20 |
| flex -Cf | 304 | 612 | 333 | 298 | 550 | 318 | 468 |
| flex -CF | 272 | 520 | 317 | 263 | 486 | 310 | 655 |
| flex -Cfe | 269 | 495 | 295 | 266 | 462 | 291 | 88 |
| flex -Ce | 164 | 278 | 164 | 162 | 264 | 161 | 20 |
| flex -Cem | 167 | 273 | 163 | 165 | 259 | 161 | 19 |
| flex C++ -Cf | 304 | 583 | 320 | 302 | 550 | 325 | 477 |
| flex C++ -Cfe | 265 | 477 | 299 | 263 | 462 | 291 | 97 |
| flex C++ -Cem | 201 | 261 | 198 | 196 | 252 | 196 | 29 |
| flexc++ |  |  |  | 9 | 83 | 8 | 252 |
| RE/flex | 146 | 392 | 118 | 146 | 365 | 115 | 368 |
| RE/flex --full | 147 | 395 | 117 | 149 | 377 | 116 | 389 |
| RE/flex --fast | 201 | 804 | 185 | 201 | 727 | 184 | 459 |
| re2c | 257 | 1399 | 229 | 376 | 1088 | 340 | 133 |

`--distinct-actions`, MSVC 19.52, on Windows:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 297 | 745 | 340 | 261 | 557 | 294 | 914 |
| cookcc-cpp ecs | 288 | 731 | 327 | 255 | 560 | 288 | 86 |
| cookcc-cpp compressed | 205 | 283 | 209 | 188 | 252 | 192 | 18 |
| flex -Cf | 312 | 627 | 345 | 283 | 532 | 311 | 470 |
| flex -CF | 305 | 627 | 345 | 277 | 522 | 313 | 658 |
| flex -Cfe | 281 | 526 | 313 | 257 | 444 | 285 | 90 |
| flex -Ce | 196 | 268 | 200 | 184 | 245 | 188 | 22 |
| flex -Cem | 192 | 265 | 192 | 182 | 246 | 184 | 22 |
| flex C++ -Cf | 301 | 614 | 325 | 265 | 489 | 285 | 481 |
| flex C++ -Cfe | 269 | 503 | 293 | 240 | 417 | 262 | 100 |
| flex C++ -Cem | 194 | 259 | 193 | 178 | 232 | 179 | 32 |
| flexc++ |  |  |  | 16 | 52 | 15 | 252 |
| RE/flex | 122 | 405 | 105 | 118 | 372 | 102 | 328 |
| RE/flex --full | 121 | 413 | 104 | 117 | 377 | 102 | 348 |
| RE/flex --fast | 154 | 659 | 131 | 146 | 585 | 128 | 351 |
| re2c | 463 | 2248 | 382 | 330 | 904 | 281 | 150 |

Actions that only return, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 340 | 700 | 379 | 331 | 651 | 366 | 910 |
| cookcc-cpp ecs | 323 | 708 | 363 | 314 | 642 | 354 | 83 |
| cookcc-cpp compressed | 212 | 328 | 226 | 204 | 309 | 217 | 14 |
| flex -Cf | 364 | 681 | 384 | 354 | 618 | 375 | 466 |
| flex -CF | 337 | 572 | 358 | 328 | 514 | 348 | 654 |
| flex -Cfe | 319 | 554 | 340 | 310 | 497 | 327 | 86 |
| flex -Ce | 214 | 297 | 225 | 208 | 283 | 221 | 18 |
| flex -Cem | 205 | 282 | 209 | 201 | 266 | 204 | 18 |
| flex C++ -Cf | 358 | 651 | 375 | 353 | 619 | 369 | 472 |
| flex C++ -Cfe | 321 | 523 | 337 | 314 | 505 | 333 | 92 |
| flex C++ -Cem | 208 | 272 | 213 | 205 | 269 | 209 | 23 |
| flexc++ |  |  |  | 9 | 86 | 8 | 242 |
| RE/flex | 136 | 463 | 113 | 133 | 439 | 112 | 337 |
| RE/flex --full | 136 | 462 | 114 | 134 | 438 | 113 | 359 |
| RE/flex --fast | 179 | 798 | 169 | 179 | 724 | 166 | 384 |
| re2c | 488 | 2005 | 404 | 426 | 1668 | 350 | 237 |

Actions that only return, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 330 | 612 | 366 | 322 | 576 | 357 | 914 |
| cookcc-cpp ecs | 306 | 604 | 343 | 301 | 574 | 342 | 86 |
| cookcc-cpp compressed | 215 | 275 | 218 | 211 | 270 | 212 | 18 |
| flex -Cf | 344 | 614 | 378 | 329 | 556 | 363 | 467 |
| flex -CF | 303 | 520 | 342 | 294 | 477 | 337 | 655 |
| flex -Cfe | 307 | 495 | 333 | 298 | 458 | 318 | 87 |
| flex -Ce | 167 | 278 | 170 | 164 | 266 | 168 | 19 |
| flex -Cem | 172 | 271 | 169 | 167 | 259 | 167 | 18 |
| flex C++ -Cf | 350 | 577 | 381 | 344 | 556 | 374 | 476 |
| flex C++ -Cfe | 310 | 475 | 336 | 305 | 455 | 325 | 96 |
| flex C++ -Cem | 208 | 261 | 211 | 207 | 254 | 208 | 28 |
| flexc++ |  |  |  | 9 | 83 | 8 | 250 |
| RE/flex | 146 | 392 | 116 | 145 | 362 | 115 | 368 |
| RE/flex --full | 147 | 400 | 115 | 146 | 377 | 116 | 389 |
| RE/flex --fast | 200 | 786 | 184 | 199 | 756 | 184 | 459 |
| re2c | 256 | 1457 | 225 | 365 | 1067 | 333 | 138 |

Actions that only return, MSVC 19.52, on Windows:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 341 | 729 | 373 | 295 | 556 | 320 | 910 |
| cookcc-cpp ecs | 325 | 723 | 362 | 281 | 549 | 313 | 82 |
| cookcc-cpp compressed | 211 | 277 | 214 | 192 | 247 | 196 | 14 |
| flex -Cf | 315 | 630 | 346 | 282 | 522 | 311 | 468 |
| flex -CF | 307 | 623 | 347 | 277 | 517 | 310 | 656 |
| flex -Cfe | 281 | 524 | 308 | 253 | 441 | 281 | 88 |
| flex -Ce | 196 | 265 | 199 | 183 | 241 | 188 | 19 |
| flex -Cem | 193 | 265 | 192 | 182 | 240 | 184 | 19 |
| flex C++ -Cf | 302 | 607 | 323 | 264 | 479 | 284 | 478 |
| flex C++ -Cfe | 268 | 498 | 292 | 237 | 409 | 262 | 98 |
| flex C++ -Cem | 193 | 257 | 193 | 177 | 229 | 178 | 30 |
| flexc++ |  |  |  | 16 | 52 | 15 | 249 |
| RE/flex | 119 | 412 | 104 | 116 | 378 | 102 | 325 |
| RE/flex --full | 119 | 407 | 104 | 115 | 372 | 102 | 346 |
| RE/flex --fast | 154 | 660 | 131 | 145 | 586 | 127 | 348 |
| re2c | 456 | 2322 | 382 | 331 | 963 | 281 | 134 |

### Results on a Mac, 2026-12-19

The same lexers, without RE/flex, on an Apple M6 with macOS 27.3 and Apple clang 21.0.0, `-O2`. The median
run was 1% slower than the fastest on average, and 5% at most.

`--distinct-actions`:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 367 | 767 | 492 | 344 | 703 | 451 | 911 |
| cookcc-cpp ecs | 357 | 893 | 490 | 347 | 783 | 451 | 83 |
| cookcc-cpp compressed | 235 | 390 | 309 | 229 | 372 | 291 | 14 |
| flex -Cf | 362 | 706 | 446 | 343 | 657 | 421 | 467 |
| flex -CF | 346 | 683 | 439 | 333 | 649 | 422 | 655 |
| flex -Cfe | 323 | 621 | 407 | 315 | 586 | 391 | 87 |
| flex -Ce | 219 | 293 | 276 | 213 | 279 | 263 | 19 |
| flex -Cem | 232 | 319 | 276 | 224 | 307 | 270 | 19 |
| flex C++ -Cf | 360 | 697 | 442 | 335 | 643 | 412 | 471 |
| flex C++ -Cfe | 321 | 617 | 411 | 309 | 575 | 391 | 91 |
| flex C++ -Cem | 230 | 314 | 274 | 223 | 304 | 261 | 23 |
| flexc++ |  |  |  | 8 | 74 | 7 | 237 |
| re2c | 733 | 3139 | 635 | 584 | 2263 | 537 | 102 |

Actions that only return:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 396 | 867 | 588 | 373 | 784 | 547 | 909 |
| cookcc-cpp ecs | 402 | 1011 | 578 | 380 | 885 | 546 | 81 |
| cookcc-cpp compressed | 246 | 381 | 300 | 240 | 364 | 300 | 12 |
| flex -Cf | 408 | 712 | 532 | 389 | 694 | 517 | 465 |
| flex -CF | 386 | 732 | 519 | 371 | 671 | 499 | 653 |
| flex -Cfe | 358 | 628 | 479 | 344 | 606 | 461 | 85 |
| flex -Ce | 234 | 305 | 288 | 225 | 288 | 269 | 17 |
| flex -Cem | 245 | 322 | 292 | 236 | 312 | 287 | 16 |
| flex C++ -Cf | 405 | 709 | 545 | 384 | 681 | 509 | 469 |
| flex C++ -Cfe | 363 | 565 | 462 | 348 | 593 | 457 | 88 |
| flex C++ -Cem | 242 | 319 | 288 | 235 | 307 | 281 | 20 |
| flexc++ |  |  |  | 8 | 74 | 7 | 234 |
| re2c | 719 | 3144 | 642 | 580 | 2582 | 528 | 106 |
