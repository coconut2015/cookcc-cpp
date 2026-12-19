# CookCC C++ front end

[![CI](https://github.com/coconut2015/cookcc-cpp/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/coconut2015/cookcc-cpp/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/coconut2015/cookcc-cpp/branch/master/graph/badge.svg)](https://codecov.io/gh/coconut2015/cookcc-cpp)
[![License](https://img.shields.io/badge/license-Apache%202.0-blue.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)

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
cookcc_generate (TARGET calc GRAMMAR calc.hpp OUTPUT calc_parser.hpp)
```

`calc_parser.hpp` goes to the build directory, and `calc.hpp` has to `#include` it, since a build does
not change the grammar. The tool reads the grammar with the include directories, the macros and the
`CXX_STANDARD` of the target, and runs again when the grammar changes. `FLAGS` adds compiler flags,
`DEPENDS` more files that it depends on, and `SOURCES` names the sources that include the grammar, so
that the warning about unknown attributes is turned off for these only. When several targets use a
grammar, put it in a library that they link, and call `cookcc_generate ()` for the library only.
[cmake/CookCC.cmake](cmake/CookCC.cmake) documents all arguments. `add_subdirectory ()` and `FetchContent`
of this repository work as well.

## Building

The tool needs CMake 3.20+, a C++20 compiler and libclang 22 (on Debian and Ubuntu,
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

## Usage

The grammar class names its generated base class and the header to write it to, and derives
from the base:

```cpp
class [[cookcc::option (base = CalcLexer, output = "calc_lexer.hpp")]] Calc : public CalcLexer<Calc>
{
public:
    enum class [[cookcc::tokens]] Token { NUMBER, NAME };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number () { return std::stol (std::string (yyText ())); }

    [[cookcc::lex ("[ \t\n]+")]]
    void space () {}
};
```

```sh
cookcc-cpp --cookcc-jar cookcc.jar calc.hpp -I include -std=c++20
```

This writes `calc_lexer.hpp` next to `calc.hpp`, a class template with the tables and the lexer
(`-o` names another file). If `calc.hpp` does not include it yet, the tool adds
`#include "calc_lexer.hpp"` after its last `#include`, or right above the class when that one is
in `#if`; move it as you like, since any `#include` that ends in `calc_lexer.hpp` counts. The
header records the class it was written for, so two grammar classes cannot overwrite each
other's header, and the tool never replaces a file it did not write. Call
`setInput ()` with a `std::istream` or a `std::string_view` (for `std::cin`, call
`std::ios::sync_with_stdio (false)` first, or it is read a char at a time), then `yyLex ()`, which returns
CookCC's number of each token (`yyTokenValue (Token::NUMBER)`) and 0 at the end of the input;
`yyValue ()` holds the value an action returned. Actions call `yyText ()`, `yyLength ()`,
`yyLess ()`, `begin ()`, `echo ()`, `yyPushInput ()` and the other members of CookCC's Java
lexers. The actions are called through the base class, so they must be public, or the class must
befriend `CalcLexer<Calc>`. The compiler warns about the tags it does not know; turn that off for
the grammar headers (`-Wno-unknown-attributes` with Clang, `-Wno-attributes` with GCC).
`--lexer-table` and `--parser-table` override the grammar's table formats.

### Parsers

A class with `[[cookcc::rule]]` tags gets a parser as well, or only a parser when it has no
`[[cookcc::lex]]` and defines its own `yyLex ()`:

```cpp
#include <iostream>
#include <string>
#include "calc_parser.hpp"

class [[cookcc::option (base = CalcParser, output = "calc_parser.hpp", start = program)]] Calc
    : public CalcParser<Calc>
{
public:
    enum class [[cookcc::tokens]] Token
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

    [[cookcc::lex (R"(.|\n)")]]
    int character () { return yyText ()[0]; }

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

    [[cookcc::rule (expr, "expr SUB expr", args = (1, 3))]]
    long sub (long a, long b) { return a - b; }

    [[cookcc::rule (expr, "expr MUL expr", args = (1, 3))]]
    long mul (long a, long b) { return a * b; }

    [[cookcc::rule (expr, "expr DIV expr", args = (1, 3))]]
    long div (long a, long b) { return a / b; }
};
```

```cpp
Calc calc;
calc.setInput (std::cin);
return calc.yyParse ();
```

- `args` gives the positions of the symbols whose values the action takes. Values are moved into
  the action, so they can be `std::unique_ptr`. A parameter must have the type that the symbol's
  actions return; anything else is an error at the rule when the parser is generated.
- A token's value cannot be a `std::string_view`, since the parser usually reads the next token
  before a rule uses the value: return `std::string (yyText ())`. Without a parser it can be one,
  valid until the next `yyLex ()`.
- A rule action that returns `int` ends the parse, and `yyParse ()` returns that value. Otherwise
  it returns 0 at the end of the input, and 1 after a syntax error that no rule recovers from. Use
  another type, such as `long`, for values.
- The value of a part with `*`, `+` or a group is a `YYNode`, a list of `YYValue`:
  `for (auto& value : node) { use (std::get<long> (value)); }`. `YYValue` is a `std::variant` of
  `std::monostate` and all the value types. A parameter of type `YYValue` takes any value, for a
  symbol that has several types or can have none, such as `NAME?`; `empty ()` tells whether there is
  one.
- Define `bool yyParseError (int token)` in the class to report errors yourself (return `true` to end
  the parse); `yyGetErrorMessage (token)` and `yyGetExpectedTokens ()` help. The actions of rules with
  `error` can call `yyClearError ()`, `yyPeekLookahead ()` and `yyPopLookahead ()`.
  `[[cookcc::option (recovery = false)]]` ends the parse at the first error, without a message.
- `[[cookcc::token_name ("...")]]` on an enumerator is the token's name in error messages.
- `[[cookcc::ignore (list = "SPACE COMMENT", capture = "COMMENT")]]` on a member function drops tokens;
  `getCapturedTerminals (1)` gives the captured ones before a symbol, which must be a token.
- Only named tokens can have a precedence, since an enum cannot hold `'+'`.

### Tags

| Tag | Goes on | Arguments |
|---|---|---|
| `[[cookcc::option (...)]]` | the grammar class | see below |
| `[[cookcc::tokens]]` | the token enum in the class | |
| `[[cookcc::left]]`, `right`, `nonassoc`, `group` | an enumerator, which starts a precedence level that the next ones share; later levels bind tighter | |
| `[[cookcc::token_name (name)]]` | an enumerator | the name in syntax error messages |
| `[[cookcc::shortcut (name, pattern)]]` | any member function | a name for a pattern, used as `{name}` |
| `[[cookcc::lex (pattern)]]` | the action of a pattern | `token =`, `state = "A,B"`, `nocase = true` |
| `[[cookcc::rule (lhs, rhs)]]` | the action of a rule | `args = (1, 3)`, `precedence =` |
| `[[cookcc::ignore (...)]]` | any member function | `list = "A B"`, `capture = "A"` |

A function can have several `lex` or several `rule` tags. What a lex action returns decides what
happens: with `token =`, the result is the token's value; without it, `void` goes on with the next
token, and `int` or the token enum is the token itself. `token = $` is the end of the input.

| Option | Default | |
|---|---|---|
| `base` | | the name of the generated base class; needed |
| `output` | | the header to generate, unless `-o` or `cookcc_generate ()` names it |
| `start` | the first rule's | the start symbol |
| `lexer_table` | `compressed` | `full`, `ecs` or `compressed`: from fast to small; `ecs` is about as fast as `full` ([benchmark](tests/benchmark/README.md)) |
| `parser_table` | `compressed` | `ecs` or `compressed` |
| `recovery` | `true` | `false` ends the parse at the first syntax error |
| `line_mode` | `false` | CookCC's line mode |
| `bol` | `false` | track the beginning of a line even when no pattern uses `^` |
| `yywrap` | `false` | call `yyWrap ()` at the end of each input |
| `warn_backup` | `false` | warn about patterns that make the lexer back up |

### Command line

`--dump-model` stops after reading the header, `--dump-xcc` prints the `.xcc` written for CookCC
and `--dump-xtx` runs CookCC and prints the tables it computed. The CookCC jar (1.0.0 or newer) comes from `--cookcc-jar` or the `COOKCC_JAR` environment
variable, and Java from `JAVA_HOME` or the `PATH`. CookCC's errors and warnings are shown at the
tags they are about; an error in a pattern is shown at its character in the C++ string.

Compiler flags (`-I`, `-D`, `-U`, `-std=`, `-isystem`, `-iquote`, `-include`) go after the
header, and anything after `--` is passed to Clang as is. The default standard is C++17. `@file`
stands for the arguments in a file, one on each line.

## License

Apache License 2.0. See [LICENSE](LICENSE).
