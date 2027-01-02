# CookCC C++ front end

[![CI](https://github.com/coconut2015/cookcc-cpp/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/coconut2015/cookcc-cpp/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/coconut2015/cookcc-cpp/branch/master/graph/badge.svg)](https://codecov.io/gh/coconut2015/cookcc-cpp)
[![License](https://img.shields.io/badge/license-Apache%202.0-blue.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)

Write lexers and LALR(1) parsers for C++ the way [CookCC](https://github.com/coconut2015/cookcc)
does for Java: patterns and grammar rules are tags on the member functions that act on them. This is
most of a calculator, from [examples/calculator/calc.hpp](examples/calculator/calc.hpp):

```cpp
#include "calc_parser.hpp"   // written by cookcc-cpp

class [[cookcc::option (base = CalcParser, output = "calc_parser.hpp", start = program)]]
Calc : public CalcParser<Calc>
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        NUMBER [[cookcc::token_name ("a number")]],
        ADD [[cookcc::left]], SUB,
        MUL [[cookcc::left]], DIV
    };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number () { return std::stol (std::string (yyText ())); }

    [[cookcc::lex ("'+'", token = ADD)]]
    [[cookcc::lex ("'-'", token = SUB)]]
    [[cookcc::lex ("'*'", token = MUL)]]
    [[cookcc::lex ("'/'", token = DIV)]]
    [[cookcc::lex ("[ \t\r]+")]]
    void skip () {}

    [[cookcc::lex (R"([()\n])")]]
    int opChar () { return yyText ()[0]; }

    // any other character is an error
    [[cookcc::lex (".")]]
    void errorChar () { std::cerr << "unexpected character '" << yyText () << "'\n"; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "line*")]]
    [[cookcc::rule (line, "'\\n'")]]
    [[cookcc::rule (line, "error '\\n'")]]
    void nothing () {}

    [[cookcc::rule (line, "expr '\\n'", args = 1)]]
    void print (long value) { std::cout << value << "\n"; }

    [[cookcc::rule (expr, "NUMBER")]]
    [[cookcc::rule (expr, "'(' expr ')'", args = 2)]]
    long same (long a) { return a; }

    [[cookcc::rule (expr, "expr ADD expr", args = (1, 3))]]
    long add (long a, long b) { return a + b; }

    // ... and the same for SUB, MUL and DIV
};
```

That is all there is to write:

- **It is an ordinary C++ class.** The tags use C++17's attribute syntax, so any C++17 compiler reads
  the file as it is. There is no separate grammar file, and no code in strings or `%{ %}` blocks.
  Compilers warn about attributes they do not know; the CMake function turns that warning off.
- **No macros to define and no hooks to set up.** The class derives from the generated one, and the
  settings are arguments of `cookcc::option`.
- **Actions are member functions.** They take typed parameters and return typed values instead of
  using `$1` and `$$`, and the types are checked when the parser is generated.

As in CookCC's Java front end, a lex action with `token =` returns that token, and what it returns,
of any type, `int` too, is the token's value. Only an action without `token =`, such as
`opChar ()`, returns an `int` as the token itself. What a rule action returns is the value of the
rule, `int` too. With `value = false` in the tag, an `int` ends the parse instead, and `yyParse ()`
returns it.

The tool reads the tags with Clang, runs CookCC to compute the tables and writes a header-only
lexer and parser with no library to link. Only a grammar with lists or groups, such as `X*` or
`(X Y)?`, also needs the header [cookcc/ast.hpp](include/cookcc/ast.hpp) for their values.

**Status: the lexer and the parser are generated; no release yet.** The tool uses the XML Table Exchange format
of CookCC (`-lang xtx`, [cookcc#93](https://github.com/coconut2015/cookcc/issues/93)). See
[DESIGN.md](DESIGN.md) for the design and [PLAN.md](PLAN.md) for the order of work.

The tags have three planned spellings: C++17 attributes (shown above) first, C++20 `static constexpr`
tag members that the compiler checks, and C++26 annotations once Clang supports them.
[FLEX.md](FLEX.md) compares the lexer with flex: what each has that the other lacks.

## Quick start

1. Build and install the tool (see [Building](#building) for what it needs):

   ```sh
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   cmake --install build --prefix <dir>
   ```

2. Get a CookCC jar with `-lang xtx`. There is no CookCC release with it yet, so build it from
   [cookcc](https://github.com/coconut2015/cookcc) master: `bash make.sh package --skip-tests`.
3. Copy [examples/calculator](examples/calculator), a small project with a grammar class, and build it
   with `-DCMAKE_PREFIX_PATH=<dir> -DCOOKCC_JAR=<jar>`.

The project generates the parser as a part of its build:

```cmake
find_package (cookcc-cpp REQUIRED)
add_executable (calc main.cpp)
cookcc_generate (TARGET calc GRAMMAR calc.hpp)
```

The `output` of `cookcc::option` in `calc.hpp` names the header to generate, relative to that file,
and `calc.hpp` has to `#include` it. The
[Quick Start](https://coconut2015.github.io/cookcc-cpp/getting-started/quick-start.html) explains the
project step by step.

## Documentation

The [user guide](https://coconut2015.github.io/cookcc-cpp/) covers writing
[lexers](https://coconut2015.github.io/cookcc-cpp/guide/lexer.html) and
[parsers](https://coconut2015.github.io/cookcc-cpp/guide/parser.html), the
[CMake function](https://coconut2015.github.io/cookcc-cpp/build/cmake.html), the
[command line](https://coconut2015.github.io/cookcc-cpp/build/command-line.html), and all
[tags and options](https://coconut2015.github.io/cookcc-cpp/reference/tags.html). Its source is in
[docs_src/](docs_src).

## Building

The tool needs CMake 3.20+, a C++17 compiler and libclang 22 (on Debian and Ubuntu,
`libclang-22-dev` from [apt.llvm.org](https://apt.llvm.org)). Running CookCC also needs Java 8+.

```sh
cmake -S . -B build -G Ninja -DLIBCLANG_ROOT=/usr/lib/llvm-22
cmake --build build
ctest --test-dir build
```

`LIBCLANG_ROOT` can be left out when LLVM 22 is in `/usr/lib/llvm-22`. On macOS it is
`$(brew --prefix llvm@22)`, and on Windows the directory where the LLVM installer put LLVM; build
there in a Visual Studio developer prompt. Source files follow
[.clang-format](.clang-format), which carries CookCC's code style over to C++.

The golden tests in `tests/grammar/` and `tests/xtx/` compare the tool's output on each header
with its `.expected` file. Those in `tests/xtx/` run CookCC, so they need its jar: configure with
`-DCOOKCC_JAR=<path to cookcc.jar>` or with `COOKCC_JAR` set. After a deliberate change,
`COOKCC_UPDATE_GOLDEN=1 ctest --test-dir build -R "grammar|xtx"` rewrites them; review the diff
before committing. `-DCOOKCC_COVERAGE=ON` builds with `--coverage` for
[gcovr](https://gcovr.com).

The tests in `tests/lexer/` generate a lexer from each grammar in every table format, compile it
with `-Wall -Wextra -Werror` and compare what it prints with what CookCC's Java lexer printed for
the same grammar and input. Those in `tests/parser/` do the same with CookCC's Java parsers, and
`tests/parser_errors/` has golden tests of the errors in value types. `tests/cmake/` installs the tool and builds the
example with it. `-DCOOKCC_TEST_CXXFLAGS=-stdlib=libc++` compiles the generated code with libc++.

The documentation is built with Sphinx and Python 3.13 or later:

```sh
pip install -r docs_src/requirements.txt
sphinx-build -W --keep-going -b html docs_src build/docs
```

The example grammars of the guide are in `tests/docs/`, where the tests compile and run them.

## License

Apache License 2.0. See [LICENSE](LICENSE).
