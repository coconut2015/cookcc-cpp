# CookCC C++ front end

Write lexers and LALR(1) parsers for C++ the way [CookCC](https://github.com/coconut2015/cookcc)
does for Java: patterns and grammar rules are tags on the member functions that act on them, so
the grammar is ordinary C++ code.

```cpp
[[cookcc::lex(R"([0-9]+)", token = INTEGER)]]
int parseInt () { return std::stoi (std::string (yyText ())); }

[[cookcc::rule(expr, "expr '+' expr", args = (1, 3))]]
int add (int a, int b) { return a + b; }
```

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

## License

Apache License 2.0. See [LICENSE](LICENSE).
