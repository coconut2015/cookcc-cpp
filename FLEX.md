# Flex and CookCC: lexer features compared

Status: reference notes, 2026-12-17. This compares the lexer of flex (2.7.x) with the lexer of
CookCC (master, 1.0.0-SNAPSHOT, which includes trailing context where neither part has a fixed length,
[cookcc#120](https://github.com/coconut2015/cookcc/pull/120)). Only lexer features are compared:
flex has no parser. CookCC's parser does what bison does.

The CookCC names below are those of the Java output. cookcc-cpp would offer the same features with
C++ names (DESIGN.md, section 8).

## Where a feature would go

cookcc-cpp gets its tables from CookCC through XTX and writes the C++ code itself (DESIGN.md,
section 2). So a missing feature lands in one of two places:

- **CookCC** when it changes the patterns, the states or the DFA. CookCC builds the tables, and XTX
  has to carry the result. The Java output gets it too.
- **cookcc-cpp** when it only changes the code around the tables. cookcc-cpp can add it alone,
  without waiting for CookCC.

## A. In flex, not in CookCC

### Patterns

| Feature | Flex | CookCC today | Where it would go |
|---|---|---|---|
| `x` flag | `(?x:r)` ignores spaces and allows comments in `r` | Not supported. `(?i:)`, `(?s:)`, `(?:)` and `(?#...)` are | CookCC (pattern parser) |
| `\a` and `\v` | Bell and vertical tab | Read as the letters `a` and `v`, without an error. This is a bug | CookCC (pattern parser) |
| All states | `<*>r` belongs to every state, including exclusive ones | Each rule lists its states | CookCC (states) |
| Case-insensitive grammar | `-i` / `%option case-insensitive` for every pattern | Only per pattern: the `nocase` attribute and `(?i:r)` | CookCC (option) |

### States

| Feature | Flex | CookCC today | Where it would go |
|---|---|---|---|
| Inclusive states | `%s`: rules without a state prefix are active in the state too | Every state is exclusive, like `%x` | CookCC (states) |
| Current state | `YY_START` | Not readable | cookcc-cpp (the code writer keeps the state) |
| Top of the state stack | `yy_top_state ()` | `yyPushLexerState` and `yyPopLexerState` only | cookcc-cpp |

### Actions and runtime

| Feature | Flex | CookCC today | Where it would go |
|---|---|---|---|
| `yymore ()` | The next match is appended to the current text | Not supported | cookcc-cpp (keep the text start) |
| `REJECT` | Go on to the next best rule or a shorter match | Not supported | CookCC: the DFA has to list every rule that each state accepts, which XTX would carry. Then cookcc-cpp |
| `input ()` | Read the next character in an action | Not supported | cookcc-cpp |
| `unput (c)` | Put a character back into the input | Not supported (`yyLess (n)` gives back only matched text) | cookcc-cpp |
| `YY_USER_ACTION` | Code run before every action | Not supported | cookcc-cpp |
| `YY_USER_INIT` | Code run before the first match | The constructor, or the `<code>` section, does the job | cookcc-cpp, if needed at all |
| Setting the line number | `yyset_lineno (n)` | `getLineNumber ()` only reads it | cookcc-cpp |
| Interactive input per buffer | `yy_set_interactive ()`, `-I` | Line mode for the whole lexer (table B) | cookcc-cpp |

### Options and reports

| Feature | Flex | CookCC today | Where it would go |
|---|---|---|---|
| No default rule | `-s` / `%option nodefault`: unmatched input is an error | The default rule always echoes unmatched input | CookCC (warning or error) and cookcc-cpp (the code for the default rule) |
| Meta-equivalence classes | `-Cm` | Not supported. `ecs`, `full` and `compressed` tables | CookCC (tables) |
| Other table variants | `-Ca` (aligned), `-CF` (fast), `-Cr` (read) | Not supported | `-Ca` would be a cookcc-cpp choice of array types; the rest CookCC |
| 7-bit lexers | `-7` | Byte lexers have 256 columns, Unicode lexers 65536 | CookCC (tables) |
| Performance report | `-p` | Not supported | CookCC |
| Short statistics | `-v` | `-lexeranalysis` writes the whole DFA, not a summary | CookCC |
| POSIX mode | `--posix` | Not supported | CookCC |
| Tables in a separate file | `--tables-file`, loaded at run time | Tables are compiled into the generated code | cookcc-cpp, from the XTX tables |

## B. In CookCC, not in flex

| Feature | CookCC | Flex |
|---|---|---|
| Named groups | `(?<name>r)` in a pattern, read with `yyText ("name")` | Not supported |
| Unicode | `unicode="true"` matches UTF-16 `char`s. `\u{1f600}` and whole characters above U+FFFF in `.`, sets and ranges | Bytes only |
| Token positions | The `position` option gives line, column and offset of each token, with a name for each input | `yylineno` only |
| Variable trailing context | `r/s` where neither part has a fixed length is always split at the end of the longest `r` whose rest matches `s` | Allowed, but flex warns about "dangerous trailing context" (`zx*/xy*`) and can split in the wrong place |
| Line mode | A `\n` ends the match right away, so the lexer never reads past the current line. For interactive input | `-I` is the closest: it does not read ahead more than it needs |
| Incomplete-state warning | Warns when a state does not handle every character, without changing the default rule | Only with `-s`, where it warns that the default rule can be matched |
| End-of-buffer marker | `-eob auto\|on\|off`: a `\0` marker is optional (on for compressed tables by default). Not in cookcc-cpp, where it makes the lexer slower | Always uses its own end-of-buffer marker |
| Lexer and parser together | One generated class holds the lexer and the LALR(1) parser | Needs bison, which is a separate tool and file |
| Grammar on the code | Patterns and rules can be annotations on the Java methods that act on them | The grammar is a separate `.l` file |
| AST nodes | Extended grammar operators (`?`, `*`, `+`, groups) give ready-made tree nodes | Not applicable |
| Yacc export | `-lang yacc` writes the grammar as a bison/yacc file | Not applicable |
| `\e` | The escape character | Not supported; `\e` is the letter `e` |
| `\s`, `\d`, `\w` and `\S`, `\D`, `\W` | White space, digits, word characters, and their opposites, also inside `[]` | Not supported; they are the letters. `[[:space:]]` and `[[:digit:]]` work in both |

## C. Features both have, under different names

| Flex | CookCC (Java output) |
|---|---|
| `ECHO` | `echo ()` |
| `BEGIN (S)` | `begin (S)` |
| `yy_push_state`, `yy_pop_state` (with `%option stack`) | `yyPushLexerState`, `yyPopLexerState` |
| `<S1,S2>r` | `<state name="S1,S2">` or a rule's `state` attribute |
| `<S><<EOF>>` | `<<EOF>>` in a state |
| `yy_set_bol` | `setBOL` |
| `yyless (n)` | `yyLess (n)` |
| `yytext`, `yyleng` | `yyText ()`, `yyLength ()` |
| `yylineno` | `getLineNumber ()` |
| `yypush_buffer_state`, `yypop_buffer_state` | `yyPushInput`, `yyPopInput` |
| `yywrap ()` | `yyWrap ()` with `yywrap="true"` |
| `YY_BUF_SIZE` | `setBufferSize` |
| `yy_flush_buffer` | `yyResetBuffer` (close, not identical) |
| `-d` (debug) | `-debug` |
| `-b` (backing-up report) | The backing-up warning |
| `-f`, `-Ce`, default (`-Cem`) | `-lexertable full`, `ecs`, `compressed` (similar, not the same layouts) |
| `{+}`, `{-}`, `[:alpha:]` | The same |
| `(?i:r)`, `(?s:r)`, `(?# ...)` | The same |
| "rule cannot be matched" | The warning for patterns that can never match |

## Notes for cookcc-cpp

- Everything in the cookcc-cpp rows of table A can come with the first C++ release, since it is code
  that cookcc-cpp writes anyway. `yymore`, `input`, `unput` and the user hooks are what C++ users of
  flex will look for first.
- `REJECT` is the one runtime feature that needs CookCC's help. It also makes every lexer that uses
  it slower, as in flex, so it should stay opt in.
- The `\a` and `\v` bug should be fixed in CookCC regardless of C++.
