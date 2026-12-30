Performance
===========

How fast the generated lexers are, compared with those of flex, flexc++, RE/flex
and re2c. Each one is the same SQL lexer, with 231 rules in the same order, 218 of
them keywords. `Real files`_ compares lexers for C, C++ and Java, and for JSON. All
lexers of a comparison found the same tokens by the same rules.

In short, for clang, gcc and MSVC on an Intel computer (for a Mac, see `On a Mac`_):

- On ordinary text, where tokens are short, cookcc-cpp is between 2% slower and 17%
  faster than flex with the same kind of large table, and 8 to 29% faster with the
  small one.
- On long tokens, such as comments and strings, it is 2 to 39% faster than flex, if each
  action has code of its own.
- The option ``long_tokens`` makes cookcc-cpp 2.5 to 3.9 times as fast on long tokens,
  and 13 to 64% faster on real C, C++ and Java files. It can also make it slower. See
  :doc:`long-tokens`.
- cookcc-cpp is faster than RE/flex on ordinary text, with every table. On long tokens,
  RE/flex ``--fast`` is faster with clang and gcc. With MSVC, cookcc-cpp is faster with
  the large tables, but not with the small one. With ``long_tokens``, cookcc-cpp is at
  least as fast with every compiler and table.
- flexc++ is much slower than all others.
- re2c is by far the fastest on long tokens, except for cookcc-cpp with ``long_tokens``:
  ``full`` is then 15 to 71% faster than re2c, and ``ecs`` is between 4% slower and 41%
  faster. On ordinary text, re2c is the fastest with clang and one of the fastest with
  MSVC, but not with gcc. It writes code instead of tables, as RE/flex ``--fast`` does.

The times on this page are in ms, and less is better. A lexer that is *10% faster* reads
10% more text in the same time.

Compared with flex
------------------

How much faster (blue) or slower (red) cookcc-cpp is than flex with the same kind of
table, without ``long_tokens``:

.. raw:: html
   :file: performance/flex-gap.svg

- *Ordinary text* is 34 MB of Python, Markdown and Java files, with a token every 2.7
  bytes. Each action has code of its own, as in a lexer whose actions do some work. The
  SQL lexer splits the comments of these files into words, so its tokens are shorter than
  those of a lexer for each language. See `Real files`_ for those.
- *Return only* is the same text, but the actions only return their token.
- *Long tokens* is 34 MB of SQL with long comments, strings and names, with a token
  every 49 bytes.

All lexers
----------

The time in ms for one of the texts above, 34 MB in memory. The lexers are in
the order of their times with clang. flex++ is another name for the C++ class of flex.
Each table of cookcc-cpp is there with and without ``long_tokens``.

flexc++ is not in the charts, as its bars would be too long. It only reads streams, and
from a file it takes 2260 to 4250 ms for ordinary text, and 390 to 650 ms for long tokens.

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

Real files
----------

Files in the language of the lexer, with a token for each comment, string and run of
spaces. The time in ms for text in memory, with clang, and actions with code of their
own. The files differ in size, so compare only the lexers in a column:

.. raw:: html
   :file: performance/real-files.svg

The most important ones as a table:

.. list-table::
   :header-rows: 1
   :widths: 44 14 14 14 14

   * - Lexer
     - C, 7.2 MB
     - C++, 16.8 MB
     - Java, 16.8 MB
     - JSON, 2.4 MB
   * - **cookcc-cpp** ``full``
     - 12.4
     - 35.6
     - 29.1
     - 2.8
   * - **cookcc-cpp** ``ecs``
     - 12.9
     - 37.0
     - 29.8
     - 3.0
   * - **cookcc-cpp** ``compressed``
     - 23.6
     - 61.3
     - 54.9
     - 6.7
   * - **cookcc-cpp** ``full``, ``long_tokens``
     - 9.3
     - 31.6
     - 21.2
     - 3.1
   * - **cookcc-cpp** ``ecs``, ``long_tokens``
     - 9.4
     - 30.8
     - 21.2
     - 2.5
   * - **cookcc-cpp** ``compressed``, ``long_tokens``
     - 15.4
     - 48.2
     - 34.6
     - 5.2
   * - flex ``-Cf``
     - 13.3
     - 36.8
     - 30.8
     - 3.1
   * - flex ``-Cfe``
     - 15.8
     - 42.9
     - 37.2
     - 3.6
   * - flex ``-Cem``
     - 28.9
     - 71.7
     - 66.4
     - 6.7
   * - RE/flex ``--fast``
     - 16.7
     - 55.2
     - 38.0
     - 5.7
   * - re2c
     - 7.4
     - 23.5
     - 16.2
     - 1.3

- The C files are headers of the Linux kernel, the C++ files headers of libstdc++ and LLVM,
  and the Java files sources of the JDK. The JSON files are data of iso-codes and of the
  .NET SDK.
- One lexer reads C, C++ and Java. It has 104 rules, 73 of them keywords. The one for JSON
  has 13 rules.
- Tokens differ a lot in length. In the C files, 17% of the tokens have 8 chars or more, but
  80% of the text is in them. The longest is a comment of 169 KB.
- re2c is the fastest. With ``long_tokens``, ``ecs`` is at least 19% faster than any table
  of flex, and at least 46% faster than RE/flex, with each compiler and on all these files.

The option long_tokens
----------------------

``long_tokens`` makes cookcc-cpp faster on long tokens, but can make it slower on
short ones. It pays off for source code whose comments are tokens, and is on by default.
:doc:`long-tokens` has the numbers, and helps you to decide.

Size
----

KB that the SQL lexer adds to the program, code and tables, with the parts of RE/flex's
library that it uses. Less is better:

.. raw:: html
   :file: performance/size.svg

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
times are from another computer, so do not compare them with those above. flexc++ takes
about 5000 ms for ordinary text, and 450 ms for long tokens.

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

Real files, as above but from the Mac: C and C++ headers of its SDK, Java sources of a
JDK, and JSON files of macOS. The time in ms for text in memory:

.. raw:: html
   :file: performance/mac/real-files.svg

.. list-table::
   :header-rows: 1
   :widths: 44 14 14 14 14

   * - Lexer
     - C, 16.8 MB
     - C++, 12.2 MB
     - Java, 16.8 MB
     - JSON, 16.2 MB
   * - **cookcc-cpp** ``full``
     - 26.1
     - 21.6
     - 27.5
     - 16.1
   * - **cookcc-cpp** ``ecs``
     - 24.0
     - 21.0
     - 25.2
     - 14.4
   * - **cookcc-cpp** ``compressed``
     - 52.3
     - 38.3
     - 51.8
     - 25.4
   * - **cookcc-cpp** ``full``, ``long_tokens``
     - 17.4
     - 19.1
     - 17.7
     - 10.0
   * - **cookcc-cpp** ``ecs``, ``long_tokens``
     - 18.1
     - 19.6
     - 18.6
     - 10.2
   * - **cookcc-cpp** ``compressed``, ``long_tokens``
     - 30.7
     - 30.4
     - 30.6
     - 23.9
   * - flex ``-Cf``
     - 28.8
     - 24.3
     - 30.2
     - 22.3
   * - flex ``-Cfe``
     - 32.7
     - 27.2
     - 34.2
     - 25.3
   * - flex ``-Cem``
     - 57.8
     - 44.7
     - 58.6
     - 46.5
   * - re2c
     - 11.2
     - 11.2
     - 11.7
     - 7.8

Here ``long_tokens`` makes every table faster on all files. Without it, ``ecs`` is 3 to 12%
faster than ``full``, and with it ``full`` is 2 to 5% faster. With it, ``ecs`` is at least
23% faster than any table of flex, and re2c is 31 to 74% faster than ``ecs``.

Choosing a table
----------------

Use ``ecs`` when the speed of the lexer matters. ``full`` is ten times as large for the
SQL lexer. Without ``long_tokens``, it is at most 7% faster on these inputs on the Intel
computer. On the Mac it is about 2% faster at most, and ``ecs`` is up to 17% faster on
long tokens. With ``long_tokens``, ``full`` is 14 to 23% faster than ``ecs`` on long
tokens. But with clang on the Intel computer it is up to 12% slower on ordinary text,
and 18% on JSON. See :doc:`table-formats`.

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
  run was 1 to 2% slower than the fastest on average, and 7% at most, so small differences
  mean little. For JSON it was 70 passes, as the file is small.
- flex and RE/flex scan the text in memory in place, and re2c reads it directly.
  cookcc-cpp and the C++ class of flex copy it through a small buffer.

Three grammars on two computers do not decide which generator is faster for yours.
:source:`tests/benchmark/README.md <tests/benchmark/README.md>` says how to run the
comparison, and ``tests/benchmark/generators/`` has the scripts.
