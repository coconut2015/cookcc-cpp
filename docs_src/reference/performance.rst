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

Real files
----------

Files in the language of the lexer, with a token for each comment, string and run of
spaces. MB/s for text in memory, with clang, and actions with code of their own:

.. list-table::
   :header-rows: 1
   :widths: 44 14 14 14 14

   * - Lexer
     - C
     - C++
     - Java
     - JSON
   * - **cookcc-cpp** ``full``
     - 579
     - 471
     - 576
     - 857
   * - **cookcc-cpp** ``ecs``
     - 555
     - 453
     - 562
     - 816
   * - **cookcc-cpp** ``compressed``
     - 304
     - 274
     - 305
     - 361
   * - **cookcc-cpp** ``full``, ``long_tokens``
     - 768
     - 531
     - 793
     - 788
   * - **cookcc-cpp** ``ecs``, ``long_tokens``
     - 763
     - 544
     - 792
     - 956
   * - **cookcc-cpp** ``compressed``, ``long_tokens``
     - 466
     - 348
     - 485
     - 464
   * - flex ``-Cf``
     - 540
     - 456
     - 545
     - 789
   * - flex ``-Cfe``
     - 454
     - 391
     - 451
     - 674
   * - flex ``-Cem``
     - 248
     - 234
     - 253
     - 360
   * - RE/flex ``--fast``
     - 428
     - 304
     - 441
     - 420
   * - re2c
     - 969
     - 713
     - 1037
     - 1790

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

Real files, as above but from the Mac: C and C++ headers of its SDK, Java sources of a
JDK, and JSON files of macOS. MB/s for text in memory:

.. list-table::
   :header-rows: 1
   :widths: 44 14 14 14 14

   * - Lexer
     - C
     - C++
     - Java
     - JSON
   * - **cookcc-cpp** ``full``
     - 644
     - 566
     - 609
     - 1004
   * - **cookcc-cpp** ``ecs``
     - 698
     - 583
     - 666
     - 1128
   * - **cookcc-cpp** ``compressed``
     - 321
     - 319
     - 324
     - 637
   * - **cookcc-cpp** ``full``, ``long_tokens``
     - 962
     - 640
     - 947
     - 1622
   * - **cookcc-cpp** ``ecs``, ``long_tokens``
     - 927
     - 625
     - 902
     - 1586
   * - **cookcc-cpp** ``compressed``, ``long_tokens``
     - 546
     - 402
     - 549
     - 680
   * - flex ``-Cf``
     - 582
     - 502
     - 555
     - 727
   * - flex ``-Cfe``
     - 513
     - 448
     - 491
     - 640
   * - flex ``-Cem``
     - 290
     - 273
     - 286
     - 349
   * - re2c
     - 1495
     - 1086
     - 1436
     - 2076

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
