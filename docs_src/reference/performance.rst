Performance
===========

How fast the generated lexers are, compared with those of flex, flexc++, RE/flex
and re2c. Each one is the same SQL lexer, with 231 rules in the same order, 218 of
them keywords. All of them found the same tokens by the same rules.

In short, for clang, gcc and MSVC on an Intel computer (for a Mac, see `On a Mac`_):

- On ordinary text, where tokens are short, cookcc-cpp is at most 8% slower than flex
  with the same kind of large table, and faster with the small one. With gcc and MSVC,
  it can be faster with the large ones too, if the actions only return a token.
- On long tokens, such as comments and strings, it is as fast as flex or faster.
- cookcc-cpp is faster than RE/flex on ordinary text, with every table. On long tokens,
  RE/flex ``--fast`` is faster with clang and gcc, but not with MSVC.
- flexc++ is much slower than all others.
- re2c is by far the fastest on long tokens. On ordinary text it is the fastest with
  clang and MSVC, but not with gcc. It writes code instead of tables, as RE/flex
  ``--fast`` does.

Compared with flex
------------------

How much faster (blue) or slower (red) cookcc-cpp is than flex with the same kind of
table:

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
numbers are for a file. flex++ is another name for the C++ class of flex.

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
Reading from a file is slower for cookcc-cpp and flex, by up to about 11% in WSL and 24%
on Windows. On the Mac it is up to 12% for cookcc-cpp.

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
     - 915
   * - **cookcc-cpp** ``ecs``
     - 85
     - 89
     - 88
   * - **cookcc-cpp** ``compressed``
     - 17
     - 20
     - 19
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

Where the time goes
-------------------

The inputs differ in the number of tokens, so they show what a token costs, and what
each of its bytes adds. These are estimates from SQL with short and with long tokens,
for actions with code of their own, on the Intel computer. They assume that a byte
costs the same in both, which is not quite true, so compare only the large differences.
Less is better.

.. raw:: html
   :file: performance/token-cost.svg

.. raw:: html
   :file: performance/byte-cost.svg

- **Each byte:** this is where cookcc-cpp is ahead. ``ecs`` is faster than the same
  kind of table in flex. re2c turns the rules into code, and needs no table.
- **Each token:** this is where cookcc-cpp falls behind flex with the large tables, by 1
  to 2 ns, and most tokens of ordinary text are short. Why is only partly known.
- **Choosing the action** is a part of that. Rules that call the same function share
  their code, with a table of their tokens, so a lexer with one function for all
  keywords is faster on ordinary text than one with a function for each: by 13 to 25%
  with the large tables, and by 5 to 12% with ``compressed``.
  clang and gcc turn the ``switch`` of flex into a table lookup too, if its actions only
  return a token, but MSVC does not.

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

On ordinary text, cookcc-cpp is between 5% slower and 10% faster than flex with the same
kind of table, and on long tokens 9 to 44% faster. ``ecs`` is its fastest table on long
tokens. re2c is the fastest on all texts.

Choosing a table
----------------

Use ``ecs`` when the speed of the lexer matters. ``full`` is ten times as
large. On the Intel computer it is 1 to 15% faster on these inputs. On the Mac it is
about 3% faster at most, and ``ecs`` is up to 18% faster on long tokens. See
:doc:`table-formats`.

How it was measured
-------------------

- 2026-12-19, on an Intel Core Ultra 9 275HX
- clang 22.1.8 and gcc 15.2.0 with ``-O2 -std=c++17``, in Ubuntu 26.04 in WSL 2
- MSVC 19.52 with ``/O2 /std:c++17``, on Windows 11
- On the Mac: Apple clang 21.0.0 with ``-O2 -std=c++17``, on an Apple M6 with macOS 27.3
- flex 2.6.4, flexc++ 2.17.01, RE/flex 6.5.0 and re2c 4.4. All compilers got the same
  generated files. The library of RE/flex was built by its own CMake project for clang
  and gcc, with ``-O3``, and with ``/O2`` for MSVC.
- The code that makes each action different has no instructions with clang and gcc, and
  stores one number with MSVC.
- The fastest of 14 passes, in 7 runs of each program in changing order. The median
  run was 1 to 2% slower than the fastest, so small differences mean little.
- flex and RE/flex scan the text in memory in place, and re2c reads it directly.
  cookcc-cpp and the C++ class of flex copy it through a small buffer.

One grammar on two computers does not decide which generator is faster for yours.
:source:`tests/benchmark/README.md <tests/benchmark/README.md>` says how to run the
comparison, and ``tests/benchmark/generators/`` has the scripts.
