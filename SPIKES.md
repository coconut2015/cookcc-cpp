# M0 spike findings

Date: 2026-12-17. libclang 22.1.8 (Ubuntu, WSL), clang-22 and g++-15 for the compile checks.
Answers DESIGN.md open question 1 and the three M0 items in PLAN.md.

The programs are under [spikes/](spikes/): `scan.cpp` parses a header with libclang and prints, for
each class, enum, enumerator, method and field, its extent, the `[[...]]` groups the token scan finds
around it, macro expansions, attributes in the AST and (with `--types`) the method types. Inputs:
`placement.hpp` (spike 1), `types.hpp` (spike 2), `macros.hpp` (spike 3), and `crtp.cpp`, a compile
check that followed from spike 2. `spikes/run.sh` builds and runs all of it in WSL; the outputs are in
`spikes/out/*.txt`.

## Summary

- The token scan is reliable, and simpler than DESIGN.md section 5 assumed. For a member
  declaration, the extent libclang gives **includes the leading attributes**, so the tags are the
  `[[...]]` groups between the start of the extent and the declaration's name. No backward scan
  is needed inside a class.
- Enumerators are the exception: `A [[cookcc::group]]` puts the tag after the name, and the extent
  of `A` stops at the name. The tool scans the tokens just past the extent.
- Types: `clang_getFullyQualifiedName` gives exactly the spelling the generated code needs
  (`calc::NodePtr`, `std::string`, `calc::Types::Inner`), keeping typedef names and adding
  namespaces. Canonical types are for comparing, not for writing.
- Tags written by macros cannot be read, but they can always be **detected**, in two independent
  ways, so the tool reports them instead of missing them silently.
- One finding for M5: a CRTP base cannot name the grammar class's nested types at class scope. The
  value type must be named inside member function bodies.

## Spike 1: where the tags are

Results from `placement.hpp` (`out/placement.txt`):

| Declaration | Extent starts at | Where the tags are |
|---|---|---|
| Method, inline or declared only | the first `[[` | between the extent start and the name |
| `static`, `virtual` method | the first `[[` | same |
| Member function template | `template` | after `template <...>`, before the return type: still inside the extent, before the name |
| Several groups `[[a]] [[b]]` | the first `[[` | each group in order |
| One group `[[a, b]]` | `[[` | one group, two tags separated by a top-level comma |
| `[[using cookcc: lex(...)]]` | `[[` | one group; the tool must accept the C++17 `using` prefix |
| `[[nodiscard]]` and a tag, in one group or two | `[[` | same; `nodiscard` also appears in the AST (`clang_Cursor_hasAttrs` = 1), `cookcc::` never does |
| Comments between tag and declaration | the first `[[` | comments are tokens of kind `CXToken_Comment` inside the extent; skip them |
| `void f [[cookcc::lex(...)]] ()` | return type | after the name, before `(`: C++ allows it, it appertains to the function |
| Class, `enum class` | `class` / `enum` | between the class key and the name: `class [[cookcc::option(...)]] Calc` |
| Enumerator `A [[cookcc::group]],` | the name | **after the extent**; with `C [[cookcc::left]] = 5` the extent runs to `5` and the tag is inside it, after the name |
| Two declarations on one line | each its own `[[` | extents do not overlap, so each method gets its own tags |
| Data member `[[cookcc::lex(...)]] int field;` | `[[` | found like a method's: the tool reports "tag on a non-method" |
| Out-of-line definition at namespace scope, `[[...]] void Calc::f () {}` | the return type, **not** the `[[` | before the extent; leading attributes are inside the extent only for member declarations |

So the scan rule for 0.1:

- Methods, classes, enums, data members: the `[[...]]` groups from the extent start up to the name,
  plus any right after the name (before `(` or the base clause).
- Enumerators: groups right after the name, inside the extent or just past it.
- Tags on an out-of-line definition are not scanned for, but they are not missed: Clang's
  unknown-attribute warning for each of them (`placement.hpp:86:3`) matches no tag the scan found,
  so the check of spike 3 reports it. The tool says "cookcc tags go on the declaration inside the
  class".

Other observations:

- `clang_tokenize` over the whole main file returns comments as tokens, and raw strings as one
  string literal token (`R"([0-9]+)"`), as DESIGN.md expected. Tokenizing the file once and
  binary-searching token offsets is enough; there is no need to tokenize each extent.
- Clang's `-Wunknown-attributes` diagnostic for each tag points at the `cookcc` token of the tag
  (for the `using` form, at `cookcc` after `using`), one diagnostic per tag, even two tags in one
  group. Spike 3 uses this.

## Spike 2: method types

Results from `types.hpp` (`out/types.txt`):

| Declared | `clang_getTypeSpelling` | canonical | `clang_getFullyQualifiedName` |
|---|---|---|---|
| `int` | `int` | `int` | `int` |
| `std::string` | `std::string` | `std::basic_string<char>` | `std::string` |
| `Text` (`using Text = std::string` in `calc`) | `Text` | `std::basic_string<char>` | `calc::Text` |
| `NodePtr&&` (typedef of `std::unique_ptr<Node>`) | `NodePtr &&` | `std::unique_ptr<calc::Node> &&` | `calc::NodePtr &&` |
| `std::unique_ptr<Node>` | `std::unique_ptr<Node>` | `std::unique_ptr<calc::Node>` | `std::unique_ptr<calc::Node>` |
| `Inner` (nested class) | `Inner` | `calc::Types::Inner` | `calc::Types::Inner` |
| `std::vector<NodePtr>` | `std::vector<NodePtr>` | `std::vector<std::unique_ptr<calc::Node>>` | `std::vector<calc::NodePtr>` |
| `auto f () { return 1.5; }` | `double` | `double` | `double` |
| `auto f () -> NodePtr` | `NodePtr` | `std::unique_ptr<calc::Node>` | `calc::NodePtr` |
| `T` in a member function template or class template | `T` | `type-parameter-0-0` | `T` |
| `Missing` (undeclared) | `int` | `int` | `int` |

What the tool does with this:

- **Spelling in generated code:** `clang_getFullyQualifiedName` of the type with `const` and
  references removed (`clang_getNonReferenceType`, then `clang_getUnqualifiedType`). It is valid
  outside the class and keeps the user's names.
- **Building the `std::variant`:** compare canonical types (`clang_equalTypes` on
  `clang_getCanonicalType`), so `std::string` and `calc::Text` are one alternative. A variant with the
  same type twice would make `std::get<T>` ill-formed.
- **Do not rely on `CXTypeKind`.** The same kind of type shows as `Typedef`, `Unexposed`, `Record` or
  `Auto`; `Elaborated` never appeared in libclang 22.
- **Templates are an error in 0.1:** an action that is a member function template, or a grammar class
  that is a class template, gives dependent types (`type-parameter-0-0`). The tool reports it.
- **Parse errors are fatal.** An unknown type silently becomes `int`, so any error diagnostic from
  libclang stops the tool; types are never trusted after one.
- `auto` return types are deduced even with `CXTranslationUnit_SkipFunctionBodies`.

### Follow-up: CRTP and the grammar's nested types

`crtp.cpp` checks the generated base class of DESIGN.md section 8 against a value type that is
nested in the grammar class (`Grammar::Inner`). The base class is instantiated at
`class Grammar : public Base<Grammar>`, when `Grammar` is still incomplete, so:

- `using value_type = std::variant<..., typename Derived::Inner>` at class scope fails on clang-22:
  `no type named 'Inner' in 'Grammar'`.
- The same alias inside `yyParse ()` compiles and runs on clang-22 and g++-15 with
  `-Wall -Wextra -Werror`, because member function bodies are instantiated later.

So the value stack is a local of `yyParse ()` (or of a member template), never a data member of the
base whose type names `Derived`'s types, and `value_type` is not a class-scope alias. This goes into
M5.

## Spike 3: tags from macros

Results from `macros.hpp` (`out/macros.txt`):

- As expected, a tag written by a macro (`#define LEX(p) [[cookcc::lex (p)]]`) is not in the file's
  tokens: the scan sees `LEX ( "x" )`.
- **Detection 1: macro expansions.** With `CXTranslationUnit_DetailedPreprocessingRecord`, each
  expansion is a `CXCursor_MacroExpansion` with its extent. An expansion between the extent start
  and the name of a declaration is in tag position. `clang_getCursorReferenced` gives the macro
  definition; tokenizing it, and the definitions of the macros it uses in turn, shows whether it
  writes `cookcc` (true for `LEX` and for `TAGS`, which only calls `LEX`; false for `NODISCARD` and
  for an empty macro).
- **Detection 2: Clang's own warnings.** Each `cookcc::` tag Clang parses, macro or not, gives one
  `-Wunknown-attributes` diagnostic. Its formatted location is the spelling location (inside the
  macro definition, `macros.hpp:19:18`), and `clang_getDiagnosticLocation` gives the expansion
  location (where `LEX` is used, `29:5`). A diagnostic whose location is not the `cookcc` token of a
  tag the scan found is a tag the scan missed. This needs no macro analysis at all, so it is the
  check to keep; detection 1 gives the better message ("tag written by macro `LEX`").
- A macro inside a tag's arguments, `[[cookcc::lex (PATTERN)]]`, is found as a tag whose argument is
  the bare identifier `PATTERN`. The tag parser reports it ("pattern must be a string literal"),
  naming the macro if there is an expansion at that spot.
- The `COOKCC(...)` macro of DESIGN.md section 5 works as designed: with `-D__COOKCC__` it becomes a
  `CXCursor_AnnotateAttr` child of the method whose spelling is the stringized tag, raw string
  intact: `cookcc:lex (R"([0-9]+)", token = INTEGER)`. Positions inside the tag are lost (only the
  macro's location is known). Detection 1 flags `COOKCC` too, since its definition contains
  `cookcc`; the tool tells them apart by the `AnnotateAttr`.

Consequence for the command line: the tool must **not** add `-Wno-unknown-attributes` when it runs
libclang, as DESIGN.md section 5 proposed. It uses the warning for detection 2 and does not show it to
the user. Since a `-Wno-unknown-attributes` in the user's flags would turn the check off silently,
the tool adds `-Wunknown-attributes -Wno-error=unknown-attributes` **after** the user's flags (the
last flag wins).

## Changes to the design

- DESIGN.md section 5: tags are read inside the declaration's extent (after the name for
  enumerators), not "just before the declaration"; the tool adds `-Wunknown-attributes` after the
  user's flags.
- DESIGN.md open question 1: answered. On that basis the owner accepted "no macros around tags" for
  0.1 (2026-12-18): a tag from a macro is always reported as an error, never missed.
- PLAN.md M2 already lists "tag hidden by a macro" as a negative test; add a tag on an out-of-line
  definition, user flags with `-Wno-unknown-attributes` plus a tag from a macro, and an enumerator
  tag with and without `= value`, the `using` prefix and a tag after the method name.
- PLAN.md M5: the value stack and `value_type` live in `yyParse ()`, not at class scope.
