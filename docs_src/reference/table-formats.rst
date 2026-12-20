Table Formats
=============

The tables can be stored in several formats, which trade size for speed. Choose
one with the options ``lexer_table`` and ``parser_table``, with ``LEXER_TABLE`` and
``PARSER_TABLE`` in CMake, or on the command line.

Lexer
-----

.. list-table::
   :header-rows: 1
   :widths: 20 80

   * - Format
     - Description
   * - ``compressed``
     - The smallest and the slowest. The default.
   * - ``ecs``
     - Characters that always behave the same share a column. Much faster than
       ``compressed``, and small enough for most programs.
   * - ``full``
     - One column for each character. Much larger than ``ecs``, and little faster without
       ``long_tokens``.

For an SQL lexer with 218 keywords, compiled with clang 22 and ``-O2``:

.. list-table::
   :header-rows: 1
   :widths: 25 25 25 25

   * - Format
     - Source code and prose
     - SQL
     - Code and tables
   * - ``compressed``
     - 215 MB/s
     - 201 MB/s
     - 16 KB
   * - ``ecs``
     - 328 MB/s
     - 284 MB/s
     - 85 KB
   * - ``full``
     - 340 MB/s
     - 296 MB/s
     - 913 KB

If the speed of the lexer matters, use ``ecs``. :doc:`performance` has more numbers,
also for other lexer generators.

Long tokens
^^^^^^^^^^^

The option ``long_tokens = true``, or ``--long-tokens`` on the command line, makes the
lexer faster for long tokens, such as comments, strings and long names, with every table
format. Text with many of them, 49 characters a token on average, was read 2.4 to 4
times as fast. On an Intel computer the option paid off for such tokens from about 8
characters. Ordinary text, with 2.7 characters a token on average, can be slower: by
up to 17% with ``full`` and ``ecs`` on a Mac, and by up to 14% with ``full`` and clang
on an Intel computer. With gcc it changed little, and with MSVC no table was slower. So
use the option for text with many long tokens, rather than for ordinary source code.
:doc:`performance` has the numbers. The lexer finds the same tokens, with up to 1 KB
more code.

.. code-block:: cpp

   class [[cookcc::option (base = MyLexer, output = "my_lexer.hpp", lexer_table = "ecs",
                           long_tokens = true)]]
   My

Keywords
^^^^^^^^

Many keywords make the tables large. Matching names with one pattern, and looking
the keywords up in the action, keeps them small.

Parser
------

.. list-table::
   :header-rows: 1
   :widths: 20 80

   * - Format
     - Description
   * - ``compressed``
     - Usually smaller. The default.
   * - ``ecs``
     - Faster, and fine for grammars with few symbols and states.
