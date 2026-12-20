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

The median run was 1 to 2% slower than the fastest on average, and 6% at most.

`--distinct-actions`, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 284 | 705 | 311 | 276 | 656 | 299 | 913 |
| cookcc-cpp ecs | 274 | 701 | 300 | 266 | 646 | 296 | 85 |
| cookcc-cpp compressed | 193 | 319 | 200 | 188 | 311 | 199 | 17 |
| flex -Cf | 312 | 692 | 337 | 307 | 613 | 325 | 470 |
| flex -CF | 297 | 571 | 327 | 287 | 515 | 313 | 657 |
| flex -Cfe | 284 | 548 | 301 | 272 | 506 | 296 | 89 |
| flex -Ce | 202 | 298 | 208 | 199 | 279 | 198 | 21 |
| flex -Cem | 195 | 286 | 194 | 190 | 267 | 192 | 21 |
| flex C++ -Cf | 301 | 647 | 320 | 301 | 603 | 316 | 475 |
| flex C++ -Cfe | 275 | 526 | 295 | 267 | 492 | 286 | 95 |
| flex C++ -Cem | 196 | 278 | 198 | 193 | 261 | 191 | 27 |
| flexc++ |  |  |  | 9 | 87 | 8 | 244 |
| RE/flex | 136 | 464 | 113 | 134 | 434 | 112 | 337 |
| RE/flex --full | 137 | 464 | 114 | 136 | 431 | 113 | 359 |
| RE/flex --fast | 183 | 824 | 169 | 179 | 711 | 166 | 384 |
| re2c | 495 | 2143 | 405 | 432 | 1604 | 355 | 228 |

`--distinct-actions`, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 277 | 704 | 308 | 269 | 633 | 299 | 916 |
| cookcc-cpp ecs | 256 | 615 | 287 | 252 | 577 | 286 | 89 |
| cookcc-cpp compressed | 195 | 280 | 198 | 193 | 271 | 195 | 20 |
| flex -Cf | 306 | 624 | 336 | 297 | 569 | 326 | 468 |
| flex -CF | 275 | 520 | 321 | 266 | 484 | 308 | 655 |
| flex -Cfe | 271 | 509 | 300 | 267 | 461 | 294 | 88 |
| flex -Ce | 167 | 286 | 165 | 162 | 269 | 163 | 20 |
| flex -Cem | 168 | 276 | 165 | 166 | 259 | 162 | 19 |
| flex C++ -Cf | 304 | 591 | 326 | 301 | 560 | 329 | 477 |
| flex C++ -Cfe | 269 | 485 | 295 | 264 | 456 | 295 | 97 |
| flex C++ -Cem | 200 | 265 | 200 | 196 | 260 | 199 | 29 |
| flexc++ |  |  |  | 9 | 83 | 8 | 252 |
| RE/flex | 148 | 387 | 119 | 147 | 366 | 115 | 368 |
| RE/flex --full | 150 | 399 | 117 | 150 | 378 | 117 | 389 |
| RE/flex --fast | 202 | 803 | 185 | 200 | 755 | 182 | 459 |
| re2c | 256 | 1392 | 228 | 385 | 1073 | 339 | 133 |

`--distinct-actions`, MSVC 19.52, on Windows:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 292 | 739 | 325 | 257 | 566 | 279 | 915 |
| cookcc-cpp ecs | 278 | 723 | 315 | 246 | 560 | 276 | 88 |
| cookcc-cpp compressed | 201 | 282 | 204 | 184 | 251 | 187 | 19 |
| flex -Cf | 311 | 634 | 344 | 283 | 531 | 309 | 470 |
| flex -CF | 306 | 629 | 347 | 276 | 523 | 310 | 658 |
| flex -Cfe | 281 | 528 | 313 | 257 | 453 | 282 | 90 |
| flex -Ce | 197 | 268 | 201 | 183 | 244 | 186 | 22 |
| flex -Cem | 194 | 266 | 194 | 183 | 244 | 184 | 22 |
| flex C++ -Cf | 300 | 615 | 327 | 265 | 489 | 280 | 481 |
| flex C++ -Cfe | 269 | 505 | 294 | 239 | 417 | 260 | 100 |
| flex C++ -Cem | 195 | 259 | 194 | 179 | 233 | 178 | 32 |
| flexc++ |  |  |  | 16 | 52 | 15 | 252 |
| RE/flex | 122 | 407 | 106 | 119 | 383 | 102 | 328 |
| RE/flex --full | 122 | 416 | 105 | 118 | 382 | 102 | 348 |
| RE/flex --fast | 155 | 659 | 132 | 147 | 588 | 127 | 351 |
| re2c | 468 | 2243 | 385 | 328 | 903 | 280 | 150 |

Actions that only return, clang 22.1.8:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 325 | 694 | 353 | 318 | 657 | 341 | 911 |
| cookcc-cpp ecs | 316 | 686 | 340 | 306 | 646 | 328 | 83 |
| cookcc-cpp compressed | 204 | 321 | 212 | 200 | 311 | 206 | 14 |
| flex -Cf | 366 | 686 | 385 | 358 | 618 | 375 | 466 |
| flex -CF | 336 | 559 | 359 | 322 | 522 | 346 | 654 |
| flex -Cfe | 321 | 540 | 340 | 310 | 509 | 328 | 86 |
| flex -Ce | 212 | 290 | 227 | 207 | 279 | 220 | 18 |
| flex -Cem | 206 | 281 | 210 | 201 | 267 | 206 | 18 |
| flex C++ -Cf | 358 | 653 | 375 | 353 | 625 | 365 | 472 |
| flex C++ -Cfe | 319 | 520 | 340 | 314 | 497 | 334 | 92 |
| flex C++ -Cem | 207 | 274 | 215 | 205 | 266 | 210 | 23 |
| flexc++ |  |  |  | 9 | 86 | 8 | 242 |
| RE/flex | 134 | 467 | 114 | 133 | 430 | 112 | 337 |
| RE/flex --full | 136 | 465 | 113 | 134 | 444 | 113 | 359 |
| RE/flex --fast | 180 | 827 | 169 | 180 | 714 | 165 | 384 |
| re2c | 489 | 2051 | 405 | 425 | 1694 | 350 | 237 |

Actions that only return, gcc 15.2.0:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 328 | 632 | 370 | 323 | 604 | 361 | 914 |
| cookcc-cpp ecs | 310 | 623 | 358 | 304 | 594 | 349 | 86 |
| cookcc-cpp compressed | 217 | 292 | 221 | 215 | 283 | 218 | 18 |
| flex -Cf | 344 | 628 | 380 | 335 | 576 | 369 | 467 |
| flex -CF | 309 | 536 | 352 | 300 | 496 | 344 | 655 |
| flex -Cfe | 310 | 510 | 337 | 303 | 479 | 324 | 87 |
| flex -Ce | 172 | 288 | 174 | 169 | 274 | 174 | 19 |
| flex -Cem | 174 | 284 | 175 | 172 | 269 | 171 | 18 |
| flex C++ -Cf | 350 | 594 | 383 | 348 | 577 | 383 | 476 |
| flex C++ -Cfe | 313 | 489 | 340 | 307 | 474 | 334 | 96 |
| flex C++ -Cem | 211 | 268 | 217 | 209 | 263 | 214 | 28 |
| flexc++ |  |  |  | 9 | 85 | 8 | 250 |
| RE/flex | 148 | 396 | 120 | 147 | 383 | 117 | 368 |
| RE/flex --full | 148 | 400 | 119 | 148 | 387 | 118 | 389 |
| RE/flex --fast | 203 | 821 | 185 | 202 | 770 | 184 | 459 |
| re2c | 262 | 1495 | 234 | 372 | 1137 | 340 | 138 |

Actions that only return, MSVC 19.52, on Windows:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 343 | 739 | 375 | 297 | 560 | 317 | 910 |
| cookcc-cpp ecs | 325 | 723 | 363 | 282 | 558 | 311 | 82 |
| cookcc-cpp compressed | 213 | 282 | 215 | 195 | 250 | 196 | 14 |
| flex -Cf | 315 | 640 | 348 | 284 | 529 | 309 | 468 |
| flex -CF | 307 | 630 | 346 | 278 | 520 | 307 | 656 |
| flex -Cfe | 281 | 529 | 311 | 256 | 450 | 279 | 88 |
| flex -Ce | 198 | 268 | 200 | 184 | 244 | 185 | 19 |
| flex -Cem | 193 | 267 | 194 | 185 | 243 | 185 | 19 |
| flex C++ -Cf | 302 | 617 | 324 | 264 | 488 | 282 | 478 |
| flex C++ -Cfe | 268 | 504 | 293 | 240 | 413 | 259 | 98 |
| flex C++ -Cem | 195 | 259 | 195 | 178 | 232 | 179 | 30 |
| flexc++ |  |  |  | 16 | 52 | 15 | 249 |
| RE/flex | 120 | 414 | 104 | 117 | 384 | 102 | 325 |
| RE/flex --full | 120 | 412 | 104 | 116 | 379 | 102 | 346 |
| RE/flex --fast | 154 | 667 | 132 | 146 | 594 | 127 | 348 |
| re2c | 457 | 2266 | 389 | 334 | 961 | 283 | 134 |

### Results on a Mac, 2026-12-19

The same lexers, without RE/flex, on an Apple M6 with macOS 27.3 and Apple clang 21.0.0, `-O2`. The median
run was 1 to 2% slower than the fastest on average, and 5% at most.

`--distinct-actions`:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 347 | 771 | 452 | 328 | 709 | 420 | 911 |
| cookcc-cpp ecs | 347 | 901 | 437 | 331 | 813 | 412 | 83 |
| cookcc-cpp compressed | 234 | 380 | 291 | 227 | 355 | 281 | 14 |
| flex -Cf | 369 | 710 | 451 | 354 | 663 | 430 | 467 |
| flex -CF | 352 | 687 | 449 | 341 | 653 | 425 | 655 |
| flex -Cfe | 326 | 624 | 413 | 320 | 593 | 398 | 87 |
| flex -Ce | 221 | 296 | 277 | 217 | 282 | 269 | 19 |
| flex -Cem | 234 | 320 | 280 | 230 | 310 | 269 | 19 |
| flex C++ -Cf | 364 | 702 | 448 | 344 | 651 | 422 | 471 |
| flex C++ -Cfe | 326 | 620 | 417 | 313 | 578 | 397 | 91 |
| flex C++ -Cem | 232 | 316 | 276 | 226 | 306 | 265 | 23 |
| flexc++ |  |  |  | 8 | 75 | 7 | 237 |
| re2c | 741 | 3181 | 651 | 603 | 2315 | 552 | 102 |

Actions that only return:

| Lexer | memory, short | memory, long | memory, corpus | file, short | file, long | file, corpus | KB |
|---|---|---|---|---|---|---|---|
| cookcc-cpp full | 377 | 865 | 512 | 358 | 776 | 490 | 909 |
| cookcc-cpp ecs | 374 | 1017 | 521 | 358 | 893 | 493 | 81 |
| cookcc-cpp compressed | 237 | 374 | 291 | 230 | 361 | 282 | 12 |
| flex -Cf | 401 | 713 | 536 | 385 | 695 | 510 | 465 |
| flex -CF | 380 | 733 | 523 | 370 | 667 | 504 | 653 |
| flex -Cfe | 351 | 627 | 472 | 340 | 605 | 458 | 85 |
| flex -Ce | 227 | 304 | 289 | 222 | 288 | 271 | 17 |
| flex -Cem | 237 | 322 | 294 | 233 | 311 | 287 | 16 |
| flex C++ -Cf | 402 | 708 | 539 | 385 | 681 | 505 | 469 |
| flex C++ -Cfe | 359 | 566 | 460 | 346 | 594 | 459 | 88 |
| flex C++ -Cem | 238 | 319 | 291 | 231 | 307 | 281 | 20 |
| flexc++ |  |  |  | 8 | 74 | 7 | 234 |
| re2c | 700 | 3073 | 628 | 579 | 2577 | 527 | 106 |
