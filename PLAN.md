# cookcc-cpp: implementation plan

Status: decisions made (section 2), M0 done ([SPIKES.md](SPIKES.md)), M1 done (CI green), M2 done
(`--dump-model`, golden tests in `tests/grammar/`), M3 done (`--dump-xcc`, `--dump-xtx`, golden
tests in `tests/xtx/`), M4 done (the lexer, tests in `tests/lexer/`), M5 done
(the parser, tests in `tests/parser/`) and M6 done (CMake, the example, macOS and Windows),
2026-12-18, and the pre-multiplied table layout with its benchmark (`tests/benchmark/`), 2026-12-19.
[DESIGN.md](DESIGN.md) says what the tool is and why; this file says in what order to build it and
how to tell each step is done. Section numbers like "D5" refer to DESIGN.md.

## 1. Where things stand

- **CookCC side is ready.** `-lang xtx` is on cookcc master (PR 122, 2026-12-17): `.xcc` takes `id`
  on patterns, rules and productions, `<action>` is optional, and the XTX output carries the tables,
  one case per pattern and one rule per production with their ids, and all warnings and errors with
  `id`, `offset` (pattern errors) and `line`. Format: cookcc `docs_src/output/xtx.rst` and `xtx.dtd`.
  There is no CookCC release with XTX yet, so the tool builds against a cookcc master jar until 1.0.
- **Machine.** WSL Ubuntu 26.04 on the MSI: LLVM/Clang 22.1.8 (`clang-22`, `libclang-22-dev`,
  libc++ 22), GCC 15.2, OpenJDK 8, Maven. Missing: CMake and Ninja
  (`sudo apt install -y cmake ninja-build`). The owner also has a Mac for checking Apple Clang.
- **Spike result (2026-12-17).** With libclang 22, `[[cookcc::lex (...)]]` gives a
  `-Wunknown-attributes` warning and is not in the AST, but the tokens are in `clang_tokenize`, just
  before the declaration: `[ [ cookcc :: lex ( "[0-9]+" ) ] ]`. That confirms the two-layer reader
  of D5.

## 2. Decisions

Decided by the owner, 2026-12-17.

| # | Question (DESIGN.md) | Decision |
|---|---|---|
| 1 | Tool language (D13 q11) | **C++17 on libclang's C API** (C++20 until 2026-12-19, but nothing used it), built with CMake. C++ contributors, no JNI, and the C API is stable across LLVM versions. |
| 2 | Lowest Clang for the tool (D13 q6) | **libclang 22 only for now**: built and tested with LLVM 22. The tool parses with its own libclang, so new syntax needs a new enough one. A lower minimum can come later if users ask, with a CI job for it. |
| 3 | C++ standard of the generated code | **C++17** (`std::variant`, `std::string_view`, `if constexpr`), so users need not move to C++20 to use it. |
| 4 | Value type (D13 q3) | **`std::variant`** of the types the actions return and take (with `const` and references removed), with typed `std::get`. A user-supplied value type can come later. |
| 5 | Option names (D13 q8) | **snake_case** (`lexer_table`), like the C++ standard library. |
| 6 | Where grammars live (D13 q2) | **One class per grammar** in the first version, as in Java. |
| 7 | Separate lexer and parser classes (D13 q5) | Later. First version: one class has both, or only one. |
| 8 | Unit test library | **doctest**, one header vendored under `third_party/`, so the build needs nothing else. |
| 9 | How the tool finds CookCC | `--cookcc <jar>`, else the `COOKCC_JAR` environment variable, else next to the tool; Java from `JAVA_HOME`, else `java` on the PATH. `cookcc_generate` takes a `COOKCC_JAR` CMake cache variable and passes it as `--cookcc`. |
| 10 | Generated code | **inja** templates (`src/codegen/templates/`), built into the tool. inja and nlohmann/json, which it needs, are vendored under `third_party/`. Decided by the owner, 2026-12-19. |

## 3. Scope: 0.1 and 1.0

0.1 is the minimum that the tool needs to have, not an official release. The first release is 1.0
(owner, 2026-12-20), and it comes after the official release of CookCC 1.0.0 (owner, 2026-12-19).

0.1 has:

- C++17 attribute spelling only (D3): `option`, `tokens` with `left`/`right`/`nonassoc`/`group`,
  `shortcut`, `lex` (pattern, token, state, nocase), `rule` (lhs, rhs, args, precedence, value),
  `ignore` (list, capture).
- Lexer: all three table formats, lexer states, BOL, `<<EOF>>`, fixed and variable trailing context,
  named groups, line mode, `yywrap`, push and pop of inputs, byte input (`char` buffer).
- Parser: both table formats, error recovery with the `error` token, the extended grammar (`?`, `*`,
  `+`, `|`, groups), typed values, `args`, ignore and capture lists.
- Output: one header, CRTP base class (D8), no runtime library. Lists and groups need
  `cookcc/ast.hpp` as well.
- Errors from the tool and from CookCC shown at the C++ source position.
- CMake function `cookcc_generate` (D10).

1.0 has all of 0.1 and these (owner, 2026-12-20):

- Positions: the `position` option, with line and column of tokens and nodes, as in CookCC. Done in
  PR 31, 2026-12-29. In a small test with very short tokens and almost no work in the actions, the
  option takes more than half of the speed.
- Unicode input (D9). Decided on 2026-12-30, after a benchmark: the lexer matches UTF-8 bytes in its
  tables and does not decode the input. [DESIGN.md](DESIGN.md) section 9 has the numbers. CookCC
  builds these tables since its PR 266. The option here is `utf8 = true`, done in PR 35, 2026-12-31.
  Lengths and offsets count bytes, columns count characters, and UTF-16 input is left to the user
  (owner, 2026-12-30; questions 9 and 10 there). The speed of the final lexers is not measured yet.
- An unrolled scanning loop in `yyLex ()`, which tests for the end of the buffer once for every 4
  characters. It takes the place of CookCC's end-of-buffer marker (`-eob`), a `\0` after the last
  character read, which does not pay off in C++ (owner, 2026-12-30). Done in PR 34, 2026-12-31. The
  final version, with `long_tokens` on, on files of 7 to 34 MB: clang 3 to 13% faster, gcc 10% faster
  to 1% slower, MSVC 8% faster to 1% slower. It was not timed on a Mac. Measured on 2026-12-30 with
  prototypes, for SQL, C, C++, Java and JSON text of 2.4 to 34 MB, all three tables, and
  `long_tokens` on, on WSL (clang, gcc) and a Mac (Apple M6, Apple clang):
  - The marker alone is slower in most cases: from 3% faster to 18% slower on WSL. On the Mac it
    was slower in 36 of 42 cases, counted with `long_tokens` off too. It also makes the tables a
    little larger, and a `\0` in the input slower.
  - The unrolled loop is 2 to 17% faster than the loop before it, and up to 32% faster for JSON. It
    adds at most 0.5 KB to a program. With `long_tokens` off, a few cases with gcc are up to 5%
    slower.
  - Both together are not better than the unrolled loop overall.
  - Example, mixed text, 34 MB, `ecs` tables, in ms for the loop before it / marker / unrolled:
    clang 100.2 / 114.6 / 97.0, gcc 100.8 / 105.4 / 96.8, Mac 78.8 / 81.3 / 66.3.
- Gaps found while building 0.1. Done in PR 22: a `LONG_TOKENS` argument for `cookcc_generate`; a
  clear error when a grammar includes its own output but has no `base`; local names in the generated
  code that can hide a lexer state; Doxygen comments on the `__COOKCC__` placeholder. Left: the
  golden tests on Windows CI; a FetchContent example and a getting-started page in the guide.
- The runtime fixes of CookCC 49cff66..7f7109b, checked against the C++ templates. Done in PRs 27 and
  28, 2026-12-29, and those for positions after `yyPushInput` and reset (d8fdbae) in PR 31. PR 28 also
  keeps token values 1 to 4 of a lexer apart from the parser's own.
- Five more bugs, found by a review of PRs 28 and 29: two in error recovery, lost input, `yyBegin ()`
  in `yyWrap ()`, and the check for old tables. Done in PR 30, 2026-12-29, with CookCC PRs 242
  and 243.
- The compressed goto tables of CookCC PR 215. Done in PR 29, 2026-12-29: the tool needs a CookCC with
  them for `compressed` parser tables and rejects older tables with an error.
- Release work: a version in the tool (`--version`) and in the CMake package, a CHANGELOG, the
  CookCC version the tool needs, and a tag with release notes.

After 1.0: C++20 tag members (D4), `COOKCC(...)` macro and structured comments, C++26 annotations
(D7, which wait until compilers support them; owner, 2026-12-20), debug output,
`compile_commands.json` reading (until then the tool takes `-I`/`-D`/`-std` on the command line).

## 4. Repository layout

```
CMakeLists.txt
include/cookcc/ast.hpp           AST, ASTNode and ASTListNode, for grammars with lists or groups
include/cookcc/cookcc.hpp        later: tag types (the placeholder base is in each -o file)
src/
    main.cpp                     command line
    reader/                      libclang: find the grammar class, methods, types, token enum
    tags/                        token scan and parsing of [[cookcc::...]] arguments
    model/                       grammar model, language-neutral (like CookCC's Document)
    xcc/                         write the model as .xcc with ids
    cookcc/                      run the CookCC jar, read XTX, map messages to C++ positions
    codegen/                     write the header: lexer tables and driver, parser tables and driver
tests/
    unit/                        doctest: tag parser, model, xcc writer, xtx reader
    grammar/                     golden tests: C++ grammar -> expected .xcc and messages
    run/                         end to end: generate, compile with clang and gcc, run on inputs
third_party/                     doctest, inja, nlohmann/json: one header each
cmake/CookCC.cmake               cookcc_generate ()
```

## 5. Milestones

Each milestone ends with its tests passing on Linux (WSL and CI) and a commit to master.

### M0. Spikes (answer D13 q1 for real)

1. Token scan before each kind of declaration: method (inline and declared only), `enum class`,
   enumerator, class. Find where the declaration's source range starts and whether leading
   attributes are inside it; handle `template <...>`, `static`, `virtual`, `[[nodiscard]]` and
   comments between tag and declaration; several tags in one `[[ ]]` and repeated `[[ ]]`.
2. Types: a method's return and parameter types, fully resolved and as spelled
   (`clang_getTypeSpelling` on canonical and written types), for `int`, `std::string`, a typedef, a
   `std::unique_ptr<Node>`, a nested class and a template parameter.
3. Tags from a macro: confirm they cannot be seen, and that the tool can detect a macro expansion at
   the spot and report it rather than miss the tag silently.

Done when: a `SPIKES.md` with the findings and small test programs under `spikes/`; DESIGN.md D13 q1
updated.

### M1. Skeleton and CI

- CMake project, `find_package (Clang)` or a `LIBCLANG_ROOT` hint, doctest, `ctest`.
- GitHub Actions on `ubuntu-latest`: install LLVM 22 (apt.llvm.org script), JDK 8; build the CookCC
  jar from `coconut2015/cookcc` at a pinned commit (cached), then build and test the tool.
- `cookcc-cpp --version` and `--help`.

Done when: CI is green with an empty test suite plus one smoke test that loads libclang.

### M2. Reader and tags to the model

- Code coverage, with plain flags and gcovr (no CMake module): a `COOKCC_COVERAGE` option adds
  `--coverage` to the tool's code; the gcc job in CI turns it on, runs `gcovr --xml` after `ctest`
  (`third_party/`, `tests/` and `spikes/` left out) and uploads the report to Codecov with
  `codecov/codecov-action`, flag `unit`, as cookcc does. Needs the `CODECOV_TOKEN` secret.
- At startup, refuse a libclang older than 22 (decision 2) with a clear message, such as
  "cookcc-cpp needs libclang 22 or newer; found 21.1.8", tested through the version check alone.
- Find classes with `[[cookcc::option]]` or any `cookcc::` tag on a member.
- Tag parser over Clang tokens: positional and `name = value` arguments, raw strings, bare
  identifiers, `(1, 3)` lists, `$`. Unknown tag names and arguments are errors at their position.
- Token enum: enumerators in order, precedence groups from `left`/`right`/`nonassoc`/`group`.
- Methods: return type and parameters give the action kind (void, int, value) as in Java, except
  that a rule's `int` is a value unless the tag has `value = false`.
- Negative tests: unknown tag, missing pattern, `token =` naming no enumerator, `args` out of range,
  `args` count not matching the parameters, two token enums, tag on a non-method, tag hidden by a
  macro (found both through macro expansions and through Clang's unknown-attribute warnings, see
  SPIKES.md), a tag from a macro still reported when the user's flags have
  `-Wno-unknown-attributes` (the tool adds `-Wunknown-attributes` after them), a tag on an
  out-of-line definition ("cookcc tags go on the declaration inside the class"), a macro inside a
  tag's arguments, an action that is a template, a libclang parse error.
- Placement tests from SPIKES.md spike 1: an enumerator tag with and without `= value`, the
  `[[using cookcc: ...]]` prefix, two tags in one group, a tag after the method name, comments
  between tag and method.

Done when: golden tests turn C++ grammars into models and report every error above with
`file:line:column`.

Done 2026-12-18: `cookcc-cpp --dump-model` prints the model; each `tests/grammar/<name>.hpp` is
checked against `<name>.expected` (exit code, model, messages), and `COOKCC_UPDATE_GOLDEN=1 ctest
-R grammar` rewrites the expected files for review. A deduced `auto` return type is spelled as its
canonical type, since its sugar can name a member typedef of another class.

### M3. `.xcc` out, XTX in

- Write the model as `.xcc` with ids. Proposed id: the index of the tag in the tool's table
  (`l12`, `r7`), so that the tool maps back to the exact tag and its source range; the `.xcc` stays
  readable with `line` comments.
- Run CookCC with `-lang xtx`, read XTX (refuse `version` > 1), check array sizes.
- Map messages back: `id` to the tag; a pattern error `offset` to a column inside the C++ string
  literal (exact for raw strings; through escapes for ordinary strings). Warnings and errors print as
  `Calculator.hpp:12:30: warning: ...`, the way compilers do.
- Negative tests: a bad pattern (offset at the start, middle, end, inside `\"` in an ordinary
  string), an unreachable pattern, a conflict, a missing CookCC jar, a CookCC from before XTX.

Done when: errors in CookCC's tables show at the right C++ column, and a good grammar gives a parsed
XTX model.

Done 2026-12-18:

- The `.xcc` ids are `l<n>` (lex), `r<n>` (rule), `s<n>` (shortcut) and `t<n>` (token group); a
  comment before each element gives the C++ place, and a message without an id is matched by its
  `.xcc` line. "(line N)" in CookCC's text (conflicts) becomes the C++ place.
- Control characters in a pattern (from `"\t"` in an ordinary string) are written as pattern
  escapes, since CookCC refuses a real new line in a character class; offsets are mapped back
  through them. Characters outside ASCII in a pattern are an error until CookCC can build tables
  that match UTF-8 bytes (DESIGN.md section 9).
- CookCC runs as `java -jar` through `/bin/sh`, so this part is POSIX only; Windows comes with M6.
- The tests that run CookCC need the jar: `-DCOOKCC_JAR=<jar>`, or `COOKCC_JAR` in the environment
  when configuring. Without it they are left out with a warning.
- CookCC gaps found and fixed in cookcc a27317b (PR 123): "Missing production for non-terminal" now
  names the rule that uses the symbol, so it is shown at that rule's tag (also inside `t*` and
  `(A t)*`), and the incomplete-state warning wording is fixed. CI builds the jar from a later
  master; `COOKCC_COMMIT` in `ci.yml` names the commit.

### M4. Lexer code

Decided by the owner, 2026-12-18:

- The generated base class is named by `[[cookcc::option (base = CalcBase)]]`, and the class
  derives from `CalcBase<Calc>`. Every generated header holds a placeholder base under
  `__COOKCC__`, so the tool's own parse never sees stale code. The placeholder is a class
  template that declares only the types that the signatures of actions can name: `ASTNode`,
  `ASTListNode`, `YYValue`, `YYCaptured` and `YYSymbol` (since M5). That is enough because the reader skips
  function bodies (`CXTranslationUnit_SkipFunctionBodies`). Only a use of another member outside a
  body, such as a `decltype` in a return type, would need more.
- Replaced the same day by the owner: the output file is named in the option as well,
  `[[cookcc::option (base = CalcLexer, output = "calclexer.h")]]`, relative to the file that holds
  the class; `-o` overrides it. A quick first parse that skips includes (`SingleFileParse`) reads
  `base` and `output` before the output exists. The full parse gets the placeholder in memory
  through libclang's unsaved files, so nothing is written before the header; when the class's file
  does not include the output yet, the parse adds `-include <output>`.
- An existing output records the grammar class (`// cookcc-cpp class: calc::Calc`) and its source
  (`// cookcc-cpp source: calc.cpp`, relative to the output). Another class is an error at the class
  and nothing is written, since copied grammar classes can point at the same output. Another source
  is a warning, so moving a file never fails. A file cookcc-cpp did not write is an error.
- The tool adds the `#include`: the check is on the text only (no preprocessor), and an include
  counts when its last path component is the output's file name, also inside `#if`. If there is
  none, one line `#include "calclexer.h"` (relative to the class's file) goes after the last
  `#include` before the class, or right above the class (above its outermost namespace or
  `extern` block) when that include is inside `#if`, or there is none. The header is written
  first and the source last, keeping its line endings and BOM, through a temporary file; the tool
  prints a note at the added line.
- The lexer tests copy each CookCC test's `.input` and the Java lexer's `.output` from
  `tests/java/lexer` into `tests/lexer/<name>/`. The C++ lexer must print the same, and no javac is
  needed at test time.

- Header with the CRTP base, tables as `static constexpr` arrays with the element type chosen from
  each array's `max`, the pre-multiplied layout for `ecs` and `full` (as cookcc PR 85).
- Driver: longest match, backup, BOL states, `<<EOF>>`, trailing context (`<trail>` and
  `<trailsplit>`), named groups (`yyText ("name")`), states (`yyBegin`), line mode, `yywrap`, input
  stack, `yyLess`, buffer refill on `std::istream` and a pointer/length input.
- `yyText ()` as `std::string_view` (D8).
- Differential tests: the CookCC repository's `tests/java/lexer` grammars, rewritten as C++ classes,
  must give the same output on the same inputs as the Java lexers. Start with `c`, `states`, `trail`,
  `vartrail`, `group`, `bol`, `eof`, `linemode`, `yywrap`, `pushinput`.

Done when: those tests pass with all three table formats, compiled with clang-22 (libc++ and
libstdc++) and gcc 15, with `-Wall -Wextra -Werror` on the generated code.

Done 2026-12-18; the pre-multiplied table layout came on 2026-12-19:

- `cookcc-cpp` writes the header named by the `output` option, or `-o <file>`, and adds its
  `#include` to the grammar file (`tests/output/`). The parts that do not depend on the grammar
  (`src/codegen/templates/lexer_runtime.inja`) follow CookCC's Java template and use
  `if constexpr` on the lexer's features. The tool emits the tables, with each element type picked
  from the array's `max`, plus `yyNext ()` for the table format and a switch in `yyLex ()` that calls the actions.
- CookCC runs with `-eob off`: the end-of-buffer marker does not pay off in C++ (section 3).
- An action that returns the token enum is turned into CookCC's number by the generated
  `yyTokenValue ()`. `yyLex ()` returns CookCC's numbers, as the Java lexer does. The value of a
  token is a `std::variant` named through `decltype` on the actions, in a struct that is defined
  after the class (SPIKES.md, spike 2).
- New options: `base`, `bol`, `yywrap`, and `--lexer-table` on the command line. The default input
  is empty, not the standard input, and `yyText ()` at the end of the input is empty, not null.
- `tests/lexer/` holds the ten grammars rewritten as C++ classes, with CookCC's inputs and outputs.
  Only `vartrail/unicodetrail` is left out, since it needs a Unicode lexer. CookCC has no input or
  output for `c`, so its lexer has a Java twin, `c_java.xcc`, whose output on a new `test.input`
  is `c.output`. CI runs these tests with libstdc++ for both compilers, and with libc++ for clang.
- A stream is read as far as its buffer goes (`in_avail ()`), so that an interactive input does
  not wait. `std::cin` synchronized with stdio has no buffer and is read a char at a time; the
  README says to call `std::ios::sync_with_stdio (false)`. Check this before the benchmarks of
  DESIGN.md section 9.
- `ecs` and `full` are one array with a row for each state, its accept value first, and a state is the
  offset of its row (cookcc PR 85). `tests/benchmark/` has the numbers: `ecs` is 10 to 29% faster
  and now about as fast as `full`. `full` gains up to 10%, and little on real text, but its table
  doubles above 65535 entries, which is 255 states.

### M5. Parser code

- LALR driver for both table formats, the `error` token and recovery, the extended grammar's internal
  rules (values as the Java template builds them, see XTX docs), `args`.
- Ignore and capture lists (`[[cookcc::ignore(list =, capture =)]]`), with the same meaning as Java's
  `@Ignore`.
- `std::variant` value stack with move-only values (`std::unique_ptr`) moved into actions;
  generation-time error when a rule's value type does not match what a consumer's parameter takes.
  The variant is in a struct defined after the class, not at class scope, so types nested in the
  grammar class work (SPIKES.md, spike 2); alternatives are merged by canonical type.
- Default syntax error message and `yyGetExpectedTokens`, with readable token names.
- Differential tests: the calculator and `tests/java/parser` grammars (calc, error, ext, book,
  tokenname) against the Java parsers' output.

Done when: those pass as in M4.

Decided by the owner, 2026-12-18: the value of an extended-grammar part (`*`, `+`, a group) is a
generated node class, `YYNode`, with the name of the part and the values of its symbols, close to
Java's `ASTNode`. There is still no runtime library.

Replaced by the owner, 2026-12-19: the node classes are not generated. They have CookCC's names,
`AST`, `ASTNode` and `ASTListNode`, and are in a header of their own, `include/cookcc/ast.hpp`. A
parameter of type `ASTNode` also takes a list.

Done 2026-12-18:

- `src/codegen/templates/parser_runtime.inja` is the driver, after CookCC's Java template. The
  tool emits the tables, the two lookups (`yyParserAction ()`, `yyParserGoto ()`) and a `yyReduce ()` switch.
- `src/codegen/value_types.cpp` finds the types each symbol can have, through the internal rules, and
  checks every parameter against them. The types match exactly: an `int` does not go to a `long`. A
  parameter of type `YYValue` takes any value. The generated code names the types through `decltype`
  on the actions, so they can be nested in the grammar class or declared after the `#include`.
- New: the option `recovery`, the tag `[[cookcc::token_name ("...")]]` on enumerators (Java's
  `@TokenName`), and `--parser-table` on the command line.
- A grammar class with only rules has no lexer; it defines `yyLex ()` itself. Its tokens have no values
  for now, so an action that takes one is an error.
- Character tokens cannot have a precedence, since the token enum holds names only, as in Java's
  annotations. The ported grammars use named tokens for such operators.
- Not ported from CookCC's tests: `position` (came in PR 31), `debug` (no debug output in 0.1),
  `api/api` (it prints the state stack with Java's `getStateString ()`), and two of the four
  `conflict` grammars, which only test the tables.
- The pre-multiplied table layout of M4 was done after M6.

### M6. Build integration

- `cmake/CookCC.cmake`: `cookcc_generate (TARGET ... GRAMMAR ...)` with the target's
  include paths and defines, the unknown-attribute flags of D6 on the grammar's sources only, and
  regeneration when the header changes.
- An `examples/calculator` that a user can copy.
- README: install, the calculator, the tag reference; CI adds macOS (Apple Clang) and Windows
  (MSVC and clang-cl) for the generated code.

Done when: the example builds on all three platforms in CI.

Done 2026-12-18; CI built the example on Linux, macOS and Windows. The macOS job was removed in PR 29
(owner, 2026-12-29): the build and all tests run on the owner's Mac by hand instead, for each PR that
changes code and before a release.

- `cookcc_generate ()` in `cmake/CookCC.cmake`, for `find_package` after an install and for
  `add_subdirectory` and `FetchContent`.
- Corrected by the owner, 2026-12-19: it had an `OUTPUT` argument, relative to the build directory.
  Only the `output` option names the header, relative to the grammar file, in builds too. The option
  is required. CMake has to know the file when it configures, before the tool may be built, so
  `cookcc_generate ()` looks for the option in the text. `-o` stays, for tests and benchmarks.
- The flags reach the tool in an `@file` written by `file (GENERATE)`, since a custom command has no
  compile language: macros and directories that are only for C++ would be lost without a message.
- A build never changes the grammar file: the new `--keep-grammar` makes a missing `#include` of the
  output an error.
- The warning flag goes to the sources in `SOURCES`, or to the whole target: CMake cannot tell which
  sources include a grammar header.
- The tool itself builds on macOS and Windows. The Windows CI jobs leave out the golden tests, whose
  messages have Unix paths.
- The open points of M4 are closed: an `#include` of the output through a relative `-I` finds the
  stand-in before the first run, one that no `-I` reaches gets a note, and file names ignore case on
  Windows and macOS.

## 6. Testing rules

- Every feature gets negative tests (bad input that must be an error, input that must not match, edge
  cases: empty input, end of input, buffer boundaries), as in cookcc.
- Generated code is compiled with warnings as errors on both clang and gcc.
- Coverage of the tool's own code is measured from M2 on (gcc, gcovr, Codecov); new code comes with
  the tests that cover it.
- Expected outputs are LF; tests run on Linux (WSL here, CI). Windows checks come with M6.
- When a CookCC bug turns up, the fix goes to cookcc with its own test there, not a workaround here.

## 7. Working rules

- Code style follows cookcc's CODE_STYLE.md where it fits C++ (4 spaces, braces on their own line, a
  space before `(`, always braces), with the Apache 2.0 header (`Copyright (c) <year>, Heng Yuan`)
  on new files. [.clang-format](.clang-format) encodes it; run `clang-format-22 -i` on changed C++
  files. Shell scripts indent with tabs, as in cookcc.
- In a grammar, the name of a class or enum goes on the line after its tags, below the `class` or `enum`
  keyword, with the base class or a short list of tokens behind it (owner, 2026-12-19). Arguments that
  fit in 100 columns stay on one line. clang-format cannot keep this layout and joins the lines again,
  so do not run it on grammar files.

  ```cpp
  class [[cookcc::option (base = CalcParser, output = "calc_parser.hpp", start = program)]]
  Calc : public CalcParser<Calc>
  ```
- Comments follow its javadoc rules, in the generated code too (owner, 2026-12-19): `@param`, `@tparam`
  and `@throws` have only the name on their line, and the description on the next one in the same
  column; `@return` has its text on the same line, with values listed by case on lines of their own.
  Types have `@author`, except in the generated code, as in CookCC's own.
- Changes go through pull requests; only changes to PLAN.md, CLAUDE.md and configuration go straight to
  master (owner, 2026-12-19). Commit messages have no `Claude-Session:` lines.
- CookCC changes that the tool needs (new XTX data, fixes) are PRs in cookcc, following cookcc's rules.
