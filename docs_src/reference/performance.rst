Performance
===========

How fast the generated lexers are, compared with those of flex, flexc++, RE/flex
and re2c. Each one is the same SQL lexer, with 231 rules in the same order, 218 of
them keywords. All of them found the same tokens by the same rules.

In short:

- On ordinary text, where tokens are short, flex is 14 to 26% faster than cookcc-cpp
  with the same kind of large table, and up to 41% faster if the actions do nothing
  but return a token. With the small tables they are about as fast.
- On long tokens, such as comments and strings, ``ecs`` is about as fast as the
  fastest tables of flex.
- On ordinary text, ``ecs`` and ``full`` are faster than RE/flex, which is faster on
  long tokens with ``--fast``. flexc++ is much slower than all others.
- re2c, which writes code instead of tables, is by far the fastest on long tokens. On
  ordinary text it is the fastest with clang, but not with gcc.

Results
-------

MB/s for text in memory, with clang 22 and gcc 15. More is better. flexc++ only
reads streams, so its numbers are for a file. flex++ is another name for the C++
class of flex.

.. list-table::
   :header-rows: 1
   :widths: 28 12 12 12 12 12 12

   * - Lexer
     - Text, clang
     - Text, gcc
     - Return only, clang
     - Return only, gcc
     - Long, clang
     - KB, clang
   * - **cookcc-cpp** ``full``
     - 277
     - 264
     - 275
     - 263
     - 602
     - 913
   * - **cookcc-cpp** ``ecs``
     - 266
     - 250
     - 267
     - 246
     - 674
     - 85
   * - **cookcc-cpp** ``compressed``
     - 183
     - 178
     - 184
     - 176
     - 317
     - 16
   * - flex ``-Cf``
     - 338
     - 333
     - 384
     - 370
     - 682
     - 470
   * - flex ``-CF``
     - 325
     - 317
     - 361
     - 349
     - 563
     - 657
   * - flex ``-Cfe``
     - 303
     - 299
     - 338
     - 321
     - 545
     - 89
   * - flex ``-Cem`` (default)
     - 194
     - 165
     - 209
     - 171
     - 284
     - 21
   * - flex C++ class, ``-Cfe``
     - 294
     - 299
     - 334
     - 333
     - 522
     - 95
   * - flexc++
     - 8
     - 8
     - 8
     - 8
     - 87
     - 244
   * - RE/flex
     - 113
     - 118
     - 114
     - 116
     - 468
     - 337
   * - RE/flex ``--fast``
     - 170
     - 184
     - 168
     - 185
     - 831
     - 384
   * - re2c
     - 407
     - 229
     - 407
     - 228
     - 2142
     - 228

- *Text* is 34 MB of Python, Markdown and Java files, with a token every 2.7 bytes.
  Each action has code of its own, as in a lexer whose actions do some work.
- *Return only* is the same text, but the actions only return their token.
- *Long* is 34 MB of long comments, strings and names, with a token every 49 bytes.
- *KB* is what the lexer adds to the program, code and tables, with the parts of
  RE/flex's library that it uses.

The other options of flex, SQL text with short tokens, and reading from files are in
:source:`tests/benchmark <tests/benchmark/README.md>`. Reading from a file is up to
9% slower for cookcc-cpp and flex.

Where the time goes
-------------------

The inputs differ in the number of tokens, so they show what a token costs, and what
each of its bytes adds. These are estimates from SQL with short and with long tokens,
for actions with code of their own:

.. list-table::
   :header-rows: 1
   :widths: 32 17 17 17 17

   * - Lexer
     - ns for a token, clang
     - ns for a byte, clang
     - ns for a token, gcc
     - ns for a byte, gcc
   * - cookcc-cpp ``ecs``
     - 7.9
     - 1.3
     - 8.9
     - 1.3
   * - flex ``-Cfe``
     - 6.0
     - 1.7
     - 5.9
     - 1.8
   * - cookcc-cpp ``compressed``
     - 8.3
     - 3.0
     - 7.3
     - 3.5
   * - flex ``-Cem``
     - 5.5
     - 3.4
     - 7.8
     - 3.4
   * - RE/flex ``--fast``
     - 14.6
     - 0.9
     - 12.7
     - 1.0
   * - re2c
     - 5.3
     - 0.4
     - 10.8
     - 0.5

- **Table layout:** for each byte, ``ecs`` is faster than the same kind of table in
  flex. re2c turns the rules into code, and needs no table.
- **Work for each token:** this is where flex wins on ordinary text, since most
  tokens are short. Why cookcc-cpp needs more time here is only partly known.
- **Choosing the action** is one part. When the actions only return a token, the
  compiler turns the ``switch`` of flex into a table lookup. That of cookcc-cpp stays
  a jump, which the processor often predicts wrong: in a simulation with valgrind, for
  93% of the tokens. So ``token = X`` is not faster than an action with code.
- **Buffer handling** is not the reason. A larger buffer did not make cookcc-cpp
  faster.

Choosing a table
----------------

Use ``ecs`` when the speed of the lexer matters. ``full`` is at most 8% faster on these
inputs, and ten times as large. See :doc:`table-formats`.

How it was measured
-------------------

- 2026-12-19, on an Intel Core Ultra 9 275HX with Ubuntu 26.04 in WSL 2
- clang 22.1.8 and gcc 15.2.0, with ``-O2 -std=c++17``
- flex 2.6.4, flexc++ 2.17.01, RE/flex 6.5.0 and re2c 4.4. The library of RE/flex was
  built by its own CMake project, with ``-O3``.
- The fastest of 14 passes, in 7 runs of each program in changing order. The median
  run was 2 to 7% slower than the fastest, so small differences mean little.
- flex and RE/flex scan the text in memory in place, and re2c reads it directly.
  cookcc-cpp and the C++ class of flex copy it through a small buffer.

One grammar on one computer does not decide which generator is faster for yours.
:source:`tests/benchmark/README.md <tests/benchmark/README.md>` says how to run the
comparison, and ``tests/benchmark/generators/`` has the scripts.
