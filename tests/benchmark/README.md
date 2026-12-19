# Lexer benchmark

`bench.sh` compares the speed of the lexers that two versions of cookcc-cpp generate for `sql.hpp`, the
SQL grammar of CookCC's own benchmark. It is not part of the test suite.

```sh
COOKCC_JAR=cookcc.jar CXX="clang++-22 g++-15" ./bench.sh old/cookcc-cpp new/cookcc-cpp [<text file>...]
```

For each compiler, lexer table and input it prints the fastest pass of each lexer. `short` is 32 MB
of SQL with short tokens, and `long` has long comments, strings and identifiers. A file adds real text;
CookCC's `tests/benchmark/make_corpus.py` builds one. The two lexers take turns, and the script
stops with `MISMATCH` if they find different tokens. `TABLES` picks the tables and `RUNS` the number
of runs.

## Pre-multiplied rows, 2026-12-19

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
