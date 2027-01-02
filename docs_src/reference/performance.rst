Performance
===========

How fast the generated lexers are, compared with those of flex, flexc++, RE/flex
and re2c. Each one is the same SQL lexer, with 231 rules in the same order, 218 of
them keywords. `Real files`_ compares lexers for C, C++ and Java, and for JSON. All
lexers of a comparison found the same tokens by the same rules.

In short, for clang, gcc and MSVC on an Intel computer (for a Mac, see `On a Mac`_):

- On ordinary text, where tokens are short, cookcc-cpp is 1 to 28% faster than flex with
  the same kind of large table, and 13 to 30% faster with the small one.
- On long tokens, such as comments and strings, it is 6 to 75% faster than flex, if each
  action has code of its own.
- The option ``long_tokens`` makes cookcc-cpp 2.2 to 3.1 times as fast on long tokens,
  and 19 to 72% faster on real C, C++ and Java files. Very short tokens can be a little
  slower. See :doc:`long-tokens`.
- cookcc-cpp is faster than RE/flex on ordinary text, with every table. On long tokens,
  the large tables are as fast as RE/flex ``--fast`` or faster, but the small one is slower.
  With ``long_tokens``, cookcc-cpp is faster with every compiler and table.
- flexc++ is much slower than all others.
- re2c is by far the fastest on long tokens, except for cookcc-cpp with ``long_tokens``:
  ``full`` is then 19 to 77% faster than re2c, and ``ecs`` is as fast or up to 46%
  faster. On ordinary text, re2c is the fastest with clang and MSVC, if each action has
  code of its own, but not with gcc. It writes code instead of tables, as RE/flex
  ``--fast`` does.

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
from a file it takes 2360 to 3920 ms for ordinary text, and 370 to 650 ms for long tokens.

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
Reading from a file is slower for cookcc-cpp and flex, by up to about 7% in WSL and 28%
on Windows. On the Mac it is up to 12% for cookcc-cpp. With ``long_tokens``, reading
takes a larger part of the time on long tokens: cookcc-cpp is then up to 18% slower from
a file in WSL, 31% on the Mac and 54% on Windows.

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
     - 12.8
     - 36.3
     - 29.4
     - 2.5
   * - **cookcc-cpp** ``ecs``
     - 12.1
     - 35.4
     - 28.0
     - 2.7
   * - **cookcc-cpp** ``compressed``
     - 23.4
     - 59.9
     - 52.9
     - 6.4
   * - **cookcc-cpp** ``full``, ``long_tokens``
     - 8.5
     - 28.9
     - 19.7
     - 2.1
   * - **cookcc-cpp** ``ecs``, ``long_tokens``
     - 8.9
     - 28.9
     - 20.3
     - 2.1
   * - **cookcc-cpp** ``compressed``, ``long_tokens``
     - 14.1
     - 43.8
     - 32.3
     - 4.7
   * - flex ``-Cf``
     - 13.4
     - 36.9
     - 31.2
     - 3.1
   * - flex ``-Cfe``
     - 16.0
     - 43.1
     - 37.5
     - 3.6
   * - flex ``-Cem``
     - 29.3
     - 72.5
     - 67.1
     - 6.7
   * - RE/flex ``--fast``
     - 16.8
     - 55.0
     - 38.3
     - 5.7
   * - re2c
     - 7.4
     - 23.4
     - 16.5
     - 1.4

- The C files are headers of the Linux kernel, the C++ files headers of libstdc++ and LLVM,
  and the Java files sources of the JDK. The JSON files are data of iso-codes and of the
  .NET SDK.
- One lexer reads C, C++ and Java. It has 104 rules, 73 of them keywords. The one for JSON
  has 13 rules.
- Tokens differ a lot in length. In the C files, 17% of the tokens have 8 chars or more, but
  80% of the text is in them. The longest is a comment of 169 KB.
- re2c is the fastest. With ``long_tokens``, ``ecs`` is at least 28% faster than any table
  of flex, and at least 55% faster than RE/flex, with each compiler and on all these files.

The option long_tokens
----------------------

``long_tokens`` makes cookcc-cpp faster on long tokens, but can make it a little slower
on very short ones. It pays off for source code whose comments are tokens, and is on by default.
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
     - 17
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
     - 216
     - 107
     - 150

Sharing a function
------------------

Rules that call the same function share their code, with a table of their tokens. So a
lexer with one function for all rules is faster than one with a function for each: on
ordinary text, on the Intel computer and without ``long_tokens``, by 9 to 17% with the
large tables, and by 3 to 4% with ``compressed``. clang and gcc turn the ``switch`` of
flex into a table lookup too, if its actions only return a token, but MSVC does not.

On a Mac
--------

The same lexers on an Apple M6, compiled with Apple clang. RE/flex was left out. These
times are from another computer, so do not compare them with those above. flexc++ takes
about 5200 ms for ordinary text, and 460 ms for long tokens.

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

On ordinary text, cookcc-cpp is 11 to 25% faster than flex with the same kind of table,
and on long tokens 27 to 69%, if each action has code of its own. ``ecs`` is its fastest
table on long tokens, but with ``long_tokens`` it is ``full``, which is then 9% faster
than re2c. On ordinary text, re2c is the fastest if each action has code of its own, and
``full`` with ``long_tokens`` if the actions only return their token. ``long_tokens`` makes
``full`` 7 to 13% faster there, and ``ecs`` between 2% slower and 3% faster.

Real files, as above but from the Mac: C and C++ headers of its SDK, Java sources of a
JDK, and JSON files of macOS and Apple's developer tools. The time in ms for text in
memory:

.. raw:: html
   :file: performance/mac/real-files.svg

.. list-table::
   :header-rows: 1
   :widths: 44 14 14 14 14

   * - Lexer
     - C, 16.8 MB
     - C++, 12.2 MB
     - Java, 16.8 MB
     - JSON, 16.8 MB
   * - **cookcc-cpp** ``full``
     - 26.1
     - 21.6
     - 27.8
     - 10.8
   * - **cookcc-cpp** ``ecs``
     - 24.4
     - 21.3
     - 25.7
     - 10.8
   * - **cookcc-cpp** ``compressed``
     - 46.0
     - 34.9
     - 45.1
     - 20.4
   * - **cookcc-cpp** ``full``, ``long_tokens``
     - 14.9
     - 16.5
     - 15.7
     - 6.3
   * - **cookcc-cpp** ``ecs``, ``long_tokens``
     - 15.9
     - 17.4
     - 16.8
     - 7.3
   * - **cookcc-cpp** ``compressed``, ``long_tokens``
     - 28.4
     - 27.6
     - 28.5
     - 20.0
   * - flex ``-Cf``
     - 28.9
     - 24.3
     - 30.2
     - 24.4
   * - flex ``-Cfe``
     - 32.6
     - 27.2
     - 34.1
     - 27.8
   * - flex ``-Cem``
     - 57.9
     - 44.7
     - 58.6
     - 51.3
   * - re2c
     - 11.2
     - 11.1
     - 11.7
     - 7.8

Here ``long_tokens`` makes every table faster on all files. Without it, ``ecs`` is up to
8% faster than ``full``, and with it ``full`` is 5 to 16% faster. With it, ``ecs`` is at
least 38% faster than any table of flex. re2c is 42 to 56% faster than ``ecs`` on C, C++
and Java, but 6% slower on JSON.

Half of the JSON text is in strings of 16 to 68 KB. Most JSON files have none that long,
so these times say little about them. flex starts such a string again each time it fills its
buffer, so from a file it needs up to 2.4 times as long here. Its C++ class always does, as
it copies text in memory too.

Choosing a table
----------------

Use ``ecs`` when the speed of the lexer matters. ``full`` is ten times as large for the
SQL lexer. Without ``long_tokens``, it is between 6% slower and 7% faster on these inputs
on the Intel computer. On the Mac it is about 1% faster at most, and ``ecs`` is up to 17%
faster on long tokens. With ``long_tokens``, ``full`` is 19 to 22% faster than ``ecs`` on
long tokens, and between 4% slower and 16% faster on the other texts. See
:doc:`table-formats`.

How it was measured
-------------------

- 2027-01-01, on an Intel Core Ultra 9 275HX
- clang 22.1.8 and gcc 15.2.0 with ``-O2 -std=c++17``, in Ubuntu 26.04 in WSL 2
- MSVC 19.52 with ``/O2 /std:c++17``, on Windows 11
- On the Mac: Apple clang 21.0.0 with ``-O2 -std=c++17``, on an Apple M6 with macOS 27.3
- flex 2.6.4, flexc++ 2.17.01, RE/flex 6.5.0 and re2c 4.4. All compilers got the same
  generated files. The library of RE/flex was built by its own CMake project for clang
  and gcc, with ``-O3``, and with ``/O2`` for MSVC.
- The code that makes each action different has no instructions with clang and gcc, and
  stores one number with MSVC.
- The fastest of 14 passes, in 7 runs of each program in changing order. The median
  run was 1 to 2% slower than the fastest on average, and 6% at most, so small differences
  mean little. For JSON it was 70 passes, as the file is small.
- flex and RE/flex scan the text in memory in place, and re2c reads it directly.
  cookcc-cpp and the C++ class of flex copy it through a small buffer.

Three grammars on two computers do not decide which generator is faster for yours.
:source:`tests/benchmark/README.md <tests/benchmark/README.md>` says how to run the
comparison, and ``tests/benchmark/generators/`` has the scripts.
