# CookCC C++ front end

Write lexers and LALR(1) parsers for C++ the way [CookCC](https://github.com/coconut2015/cookcc)
does for Java: patterns and grammar rules are tags on the member functions that act on them, so
the grammar is ordinary C++ code.

```cpp
[[cookcc::lex(R"([0-9]+)", token = INTEGER)]]
long parseInt () { return std::stol (std::string (yyText ())); }

[[cookcc::rule(expr, "expr '+' expr", args = (1, 3))]]
long add (long a, long b) { return a + b; }
```

As in CookCC's Java front end, a rule action that returns `int` ends the parse with that value,
so the example uses `long` for its values.

The tool reads the tags with Clang, runs CookCC to compute the tables and writes a header-only
lexer and parser with no runtime dependencies.

**Status: design stage. Nothing is implemented yet.** It uses the XML Table Exchange format of
CookCC (`-lang xtx`, [cookcc#93](https://github.com/coconut2015/cookcc/issues/93)). See
[DESIGN.md](DESIGN.md) for the design and [PLAN.md](PLAN.md) for the order of work.

The tags have three planned spellings: C++17 attributes (shown above) first, C++20 `static constexpr`
tag members that the compiler checks, and C++26 annotations once Clang supports them.
[FLEX.md](FLEX.md) compares the lexer with flex: what each has that the other lacks.

## Building

The tool needs CMake 3.20+, a C++20 compiler and libclang 22 (on Debian and Ubuntu,
`libclang-22-dev` from [apt.llvm.org](https://apt.llvm.org)). Running CookCC also needs Java 8+.

```sh
cmake -S . -B build -G Ninja -DLIBCLANG_ROOT=/usr/lib/llvm-22
cmake --build build
ctest --test-dir build
```

`LIBCLANG_ROOT` can be left out when LLVM 22 is in `/usr/lib/llvm-22`. Source files follow
[.clang-format](.clang-format), which carries CookCC's code style over to C++.

The golden tests in `tests/grammar/` compare the tool's output on each header with its
`.expected` file. After a deliberate change, `COOKCC_UPDATE_GOLDEN=1 ctest --test-dir build -R
grammar` rewrites them; review the diff before committing. `-DCOOKCC_COVERAGE=ON` builds with
`--coverage` for [gcovr](https://gcovr.com).

## Usage

Code generation is not written yet. For now the tool reads a grammar header and prints what it
found, or the errors with their `file:line:column`:

```sh
cookcc-cpp --dump-model calculator.hpp -I include -std=c++20
```

Compiler flags (`-I`, `-D`, `-U`, `-std=`, `-isystem`, `-iquote`, `-include`) go after the
header, and anything after `--` is passed to Clang as is. The default standard is C++17.

## License

Apache License 2.0. See [LICENSE](LICENSE).
