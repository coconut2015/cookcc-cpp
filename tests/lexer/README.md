# Lexer tests

Each directory is one of CookCC's `tests/java/lexer` tests, with its grammars rewritten as C++
classes. Its inputs and the outputs of CookCC's Java lexers are copied as they are. For each grammar
and each table format (`full`, `ecs`, `compressed`), [run_lexer.cmake](run_lexer.cmake) does this:

1. generates the lexer with `cookcc-cpp -o <name>_lexer.hpp --lexer-table <format>`;
2. compiles it with [driver.cpp](driver.cpp) and `-Wall -Wextra -Wshadow -Werror`;
3. runs it on the input, in the test's directory;
4. compares what it prints with `<name>.output`.

`driver.cpp` calls `yyLex ()` once, as the `main ()` of a generated Java lexer does. A grammar
that defines `GRAMMAR_HAS_MAIN` runs its own `testMain ()` instead. After the input, the driver
takes a buffer size for `yySetBufferSize ()`, and `mem` to read the input through
`yySetInput (std::string_view)` ([driver_input.hpp](driver_input.hpp)). Eleven grammars also run
with buffers of 1, 3 and 7 chars and from memory (`lexer.<name>.buf1`, `.buf3`, `.buf7`, `.mem`).

The option `long_tokens` is on by default, so all these tests use it. All grammars also run with
`--no-long-tokens` (`lexer.<name>.plain`), and those eleven with a buffer of 7 chars too
(`lexer.<name>.plain7`). It must not change the output.

`api/` is not from CookCC. It covers the errors of `yyLess ()`, `yyPopInput ()`,
`yyPopLexerState ()` and `yySetBufferSize ()`, and `view` has
`std::string_view` values, which only a grammar without a parser can have, and `unmatched` has no
pattern for some characters, which CookCC's default rule copies to the output. Their outputs were
checked by hand.

`manystates/` is not from CookCC either. Its DFA has more than 255 states, so that the `full` table
needs `std::uint32_t` entries, and the test checks that it does. Its output comes from a separate
longest match with Python's regular expressions.

`escape/classes` has three rules that CookCC's does not, for `$`, `#` and `@`. They match the last two
lines of its input, and the last seven lines of its output were checked by hand.

`backup/` is not from CookCC either. Its matches go back over one or many characters, and several of
its rules share a function. The output of `backup` comes from a separate longest match with Python's
regular expressions. That of `gaps` is from a lexer of cookcc-cpp ba470e4, which remembered the last
match at each char, and was checked by hand.

`bol/emptymatch`, `bol/wrapbol`, `bol/setbol` and `yywrap/nested` are CookCC's `LexerEmptyMatchTest`,
`LexerWrapBOLTest` and `LexerStateTest`, which are unit tests in Java. Each runs many inputs from its own
`testMain ()`, and those in `bol/` run each with several buffer sizes ([run_input.hpp](bol/run_input.hpp)).
Their outputs are what the Java tests expect. `bol/readerror` and `bol/wraperror` are its
`LexerReadErrorTest`: an input or a `yyWrap ()` that throws once ([run_error.hpp](bol/run_error.hpp)).
`bol/readavail` is not from CookCC: it has stream buffers that throw in other places.
`yywrap/wrapstate` and `yywrap/wrapstatebol` are CookCC's `LexerWrapStateTest`, `yyBegin ()` in
`yyWrap ()`, with cases for exceptions that were worked out by hand
([run_wrap.hpp](yywrap/run_wrap.hpp)). `yywrap/wrapinside` is not from CookCC: `yyWrap ()` changes
the input in the middle of a token. Its output was worked out by hand.

`position/` has CookCC's `position` test (`position`, `poslines`, `reset`), and its unit test
`LexerPositionTest` (`random`, and `randomline` in line mode): random inputs with includes, whose
positions the test counts itself ([run_position.hpp](position/run_position.hpp)). The cases with
exceptions and those of `yyResetBuffer ()` with two inputs are not from CookCC. Neither is the end of
the token after `yyResetBuffer ()`, which moved in CookCC's Java lexers until cookcc 9b12bcd0.

`states/names` is not from CookCC either. Its lexer states are named `state`, `start` and `end`, which
the generated code must not use for its own variables: `-Wshadow`, and `/W4` of MSVC, warn about that.
Its output was checked by hand.

`longtokens/` is not from CookCC either. Its grammars have the option `long_tokens`. Their outputs come
from a separate longest match with Python's regular expressions. `places`, and `placesline` in line mode,
have tokens and buffers that end at each place of the scanning loop, and match them with the rules
themselves ([run_places.hpp](longtokens/run_places.hpp)). They also check that only line mode ends a
token at a `\n` without asking for more input.

`utf8/` is not from CookCC either. The outputs of `utf8` and `utf8case` were worked out by hand.
`utf8case` has what `nocase` matches and what it does not, such as `ß` and `ss`. `utf8pos` compares the
positions of tokens in random text, with bytes that are not part of a character, with what the test
decodes itself from the table of UTF-8 byte sequences in the Unicode standard.

CookCC's `c` test has a grammar but no input. `c/c_java.xcc` is its lexer, with a `main ()` that
prints each token's number. `c/c.output` is what CookCC's Java output printed for `c/test.input`,
built from cookcc a27317b with `-class Lexer`.

`tests/output/` checks how the tool writes the output file and adds its `#include`.
