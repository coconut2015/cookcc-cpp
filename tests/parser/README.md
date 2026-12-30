# Parser tests

Most of these are CookCC's `tests/java/parser` tests, with their grammars rewritten as C++ classes
and the inputs and the outputs of CookCC's Java parsers copied. For each grammar and each table
format (`ecs`, `compressed`), [run_parser.cmake](run_parser.cmake) does this:

1. generates the parser with `cookcc-cpp -o <name>_parser.hpp`, with the format for the lexer and the
   parser;
2. compiles it with [driver.cpp](driver.cpp) and `-Wall -Wextra -Wshadow -Werror`;
3. runs it on the input, in the test's directory;
4. compares what it prints to stdout and stderr with `<name>.output`.

A C++ enum cannot hold `'+'`, so operators with a precedence are named tokens here. The expected tokens
in an error message are in the order of their numbers, so two outputs differ from Java's in that
order only: `tokenname/tokenname.output` and `conflict/nonassoc.output`.

`error/recovery` is CookCC's `ErrorRecoveryTest`, a unit test in Java, with its grammars in one. Its
output is what the Java test expects. `errormode`, `reserved`, `lexererror` and `norecovery` are
later cases of the same test: a rule reduced before the error token, and the token values 1 to 4 from the
lexer.

`position/` has CookCC's position tests: `nodepos` is `tests/java/parser/position`, `sums` is
`tests/javaap/position/Sums.java`, and `symbols` its `ParserPositionTest`. `spots` is not from CookCC:
it has error tokens, empty symbols and symbols in two inputs, and its output was worked out by hand.

`values/` is not from CookCC: `values` covers the types that values can have, and `nolexer` a class
with its own `yyLex ()` in a nested namespace. Neither is `api/lookahead`, the errors of
`yyPeekLookahead ()` and `yyPopLookahead ()`, nor `api/unknown`, a character that no rule uses,
which ends the parse. Their outputs were checked by hand. The errors in value types are golden
tests in `tests/parser_errors/`.
