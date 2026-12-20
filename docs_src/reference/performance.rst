Performance
===========

How fast the generated lexers are, compared with those of flex, flexc++, RE/flex
and re2c. Each one is the same SQL lexer, with 231 rules in the same order, 218 of
them keywords. All of them found the same tokens by the same rules.

In short, for clang, gcc and MSVC on an Intel computer (for a Mac, see `On a Mac`_):

- On ordinary text, where tokens are short, cookcc-cpp is between 2% slower and 17%
  faster than flex with the same kind of large table, and 8 to 29% faster with the
  small one.
- On long tokens, such as comments and strings, it is 2 to 39% faster than flex, if each
  action has code of its own.
- The option ``long_tokens`` makes cookcc-cpp 2.5 to 3.9 times as fast on long tokens,
  but can make it slower on ordinary text. See `The option long_tokens`_.
- cookcc-cpp is faster than RE/flex on ordinary text, with every table. On long tokens,
  RE/flex ``--fast`` is faster with clang and gcc. With MSVC, cookcc-cpp is faster with
  the large tables, but not with the small one. With ``long_tokens``, cookcc-cpp is at
  least as fast with every compiler and table.
- flexc++ is much slower than all others.
- re2c is by far the fastest on long tokens, except for cookcc-cpp with ``long_tokens``:
  ``full`` is then 15 to 71% faster than re2c, and ``ecs`` is between 4% slower and 41%
  faster. On ordinary text, re2c is the fastest with clang and one of the fastest with
  MSVC, but not with gcc. It writes code instead of tables, as RE/flex ``--fast`` does.

Compared with flex
------------------

How much faster (blue) or slower (red) cookcc-cpp is than flex with the same kind of
table, without ``long_tokens``:

.. raw:: html
   :file: performance/flex-gap.svg

- *Ordinary text* is 34 MB of Python, Markdown and Java files, with a token every 2.7
  bytes. Each action has code of its own, as in a lexer whose actions do some work.
- *Return only* is the same text, but the actions only return their token.
- *Long tokens* is 34 MB of SQL with long comments, strings and names, with a token
  every 49 bytes.

All lexers
----------

MB/s for text in memory, and more is better. flexc++ only reads streams, so its
numbers are for a file. flex++ is another name for the C++ class of flex. Each table of
cookcc-cpp is there with and without ``long_tokens``.

Ordinary text:

.. raw:: html
   :file: performance/text.svg

Ordinary text, with actions that only return their token:

.. raw:: html
   :file: performance/return-only.svg

Long tokens:

.. raw:: html
   :file: performance/long.svg

All numbers as tables, also for the other options of flex, SQL text with short tokens,
and reading from files, are in :source:`tests/benchmark <tests/benchmark/README.md>`.
Reading from a file is slower for cookcc-cpp and flex, by up to about 10% in WSL and 25%
on Windows. On the Mac it is up to 13% for cookcc-cpp. With ``long_tokens``, reading
takes a larger part of the time on long tokens: cookcc-cpp is then up to 18% slower from
a file in WSL, 28% on the Mac and 54% on Windows.

The option long_tokens
----------------------

``long_tokens = true`` adds a loop that skips the chars of a long token faster. How much
it changes the speed of cookcc-cpp, if each action has code of its own:

.. list-table::
   :header-rows: 1
   :widths: 36 16 16 16 16

   * -
     - clang
     - gcc
     - MSVC
     - Mac
   * - Long tokens, ``full``
     - 3.6 times
     - 3.4 times
     - 3.6 times
     - 4.0 times
   * - Long tokens, ``ecs``
     - 3.1 times
     - 2.8 times
     - 3.0 times
     - 3.0 times
   * - Long tokens, ``compressed``
     - 2.7 times
     - 2.8 times
     - 2.5 times
     - 2.4 times
   * - Ordinary text, ``full``
     - -14%
     - -3%
     - +2%
     - -11%
   * - Ordinary text, ``ecs``
     - +2%
     - -1%
     - +2%
     - -15%
   * - Ordinary text, ``compressed``
     - -2%
     - 0%
     - +6%
     - -3%

- On long tokens it helps everywhere.
- On ordinary text, the effect depends on the compiler, the computer and the table. The
  large tables are clearly slower on the Mac, and so is ``full`` with clang on the Intel
  computer. With gcc the change is at most about 3%, which is hardly more than the noise
  of the measurement. With MSVC no table is slower.
- If the actions only return their token, the changes are similar.

How long a token has to be, measured on the Intel computer with texts of names or strings,
each followed by a space. The change of the speed, from the smallest to the largest with
clang, gcc and MSVC:

.. list-table::
   :header-rows: 1
   :widths: 25 25 25 25

   * - Chars in a token
     - ``full``
     - ``ecs``
     - ``compressed``
   * - 4
     - -17% to -2%
     - -7% to -1%
     - -14% to 0%
   * - 6
     - -11% to +11%
     - -6% to +19%
     - -1% to +12%
   * - 8
     - +4% to +22%
     - +10% to +31%
     - +19% to +32%
   * - 12
     - +24% to +41%
     - +26% to +44%
     - +43% to +63%
   * - 16
     - +43% to +58%
     - +42% to +60%
     - +61% to +82%
   * - 24
     - +79% to +96%
     - +79% to +90%
     - +88% to +132%
   * - 32
     - +114% to +133%
     - +97% to +108%
     - +109% to +158%
   * - 64
     - +206% to +218%
     - +162% to +173%
     - +153% to +205%

From about 8 chars the option pays off, and at about 32 the lexer is twice as fast. Tokens
of 4 chars are slower. The lengths are averages, and varied by up to a quarter.

The loop starts after 4 chars, and skips only chars that keep the lexer in the same state,
as inside a comment, a string or a name. A long keyword gains nothing.

So turn it on for text with many long comments, strings or names, and measure it with your
own text if the speed matters. It adds at most 1 KB to the program.

Size
----

KB that the lexer adds to the program, code and tables, with the parts of RE/flex's
library that it uses:

.. list-table::
   :header-rows: 1
   :widths: 40 20 20 20

   * - Lexer
     - clang
     - gcc
     - MSVC
   * - **cookcc-cpp** ``full``
     - 913
     - 916
     - 914
   * - **cookcc-cpp** ``ecs``
     - 85
     - 88
     - 86
   * - **cookcc-cpp** ``compressed``
     - 16
     - 20
     - 18
   * - flex ``-Cf``
     - 470
     - 468
     - 470
   * - flex ``-CF``
     - 657
     - 655
     - 658
   * - flex ``-Cfe``
     - 89
     - 88
     - 90
   * - flex ``-Cem`` (default)
     - 21
     - 19
     - 22
   * - flex C++ class, ``-Cfe``
     - 95
     - 97
     - 100
   * - flexc++
     - 244
     - 252
     - 252
   * - RE/flex
     - 337
     - 368
     - 328
   * - RE/flex ``--fast``
     - 384
     - 459
     - 351
   * - re2c
     - 228
     - 133
     - 150

Sharing a function
------------------

Rules that call the same function share their code, with a table of their tokens. So a
lexer with one function for all rules is faster than one with a function for each: on
ordinary text, on the Intel computer and without ``long_tokens``, by 5 to 13% with the
large tables, and by 2 to 5% with ``compressed``. clang and gcc turn the ``switch`` of
flex into a table lookup too, if its actions only return a token, but MSVC does not.

On a Mac
--------

The same lexers on an Apple M6, compiled with Apple clang. RE/flex was left out. These
speeds are from another computer, so do not compare them with those above.

cookcc-cpp compared with flex, as above:

.. raw:: html
   :file: performance/mac/flex-gap.svg

Ordinary text:

.. raw:: html
   :file: performance/mac/text.svg

Ordinary text, with actions that only return their token:

.. raw:: html
   :file: performance/mac/return-only.svg

Long tokens:

.. raw:: html
   :file: performance/mac/long.svg

On ordinary text, cookcc-cpp is 3 to 26% faster than flex with the same kind of table,
and on long tokens 9 to 44%, if each action has code of its own. ``ecs`` is its fastest
table on long tokens, but with ``long_tokens`` it is ``full``, which is then nearly as
fast as re2c. re2c is the fastest on all texts. With ``long_tokens``, the large tables
are 11 to 17% slower on ordinary text, and then slower than the fastest tables of flex.

Choosing a table
----------------

Use ``ecs`` when the speed of the lexer matters. ``full`` is ten times as large. Without
``long_tokens``, it is at most 7% faster on these inputs on the Intel computer. On the
Mac it is about 2% faster at most, and ``ecs`` is up to 17% faster on long tokens. With
``long_tokens``, ``full`` is 14 to 23% faster than ``ecs`` on long tokens, but up to 12%
slower on ordinary text with clang on the Intel computer. See :doc:`table-formats`.

How it was measured
-------------------

- 2026-12-20, on an Intel Core Ultra 9 275HX
- clang 22.1.8 and gcc 15.2.0 with ``-O2 -std=c++17``, in Ubuntu 26.04 in WSL 2
- MSVC 19.52 with ``/O2 /std:c++17``, on Windows 11
- On the Mac: Apple clang 21.0.0 with ``-O2 -std=c++17``, on an Apple M6 with macOS 27.3
- flex 2.6.4, flexc++ 2.17.01, RE/flex 6.5.0 and re2c 4.4. All compilers got the same
  generated files. The library of RE/flex was built by its own CMake project for clang
  and gcc, with ``-O3``, and with ``/O2`` for MSVC.
- The code that makes each action different has no instructions with clang and gcc, and
  stores one number with MSVC.
- The fastest of 14 passes, in 7 runs of each program in changing order. The median
  run was 1 to 2% slower than the fastest on average, and 5% at most, so small differences
  mean little.
- flex and RE/flex scan the text in memory in place, and re2c reads it directly.
  cookcc-cpp and the C++ class of flex copy it through a small buffer.

One grammar on two computers does not decide which generator is faster for yours.
:source:`tests/benchmark/README.md <tests/benchmark/README.md>` says how to run the
comparison, and ``tests/benchmark/generators/`` has the scripts.
