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
     - One column for each character. Little or no faster than ``ecs``, and much
       larger.

For an SQL lexer with 218 keywords, on 32 MB of text, compiled with clang 22 and
``-O2``:

.. list-table::
   :header-rows: 1
   :widths: 25 25 25 25

   * - Format
     - Source code and prose
     - SQL
     - Code and tables
   * - ``compressed``
     - 178 ms
     - 181 ms
     - 19 KB
   * - ``ecs``
     - 116 ms
     - 117 ms
     - 90 KB
   * - ``full``
     - 110 ms
     - 113 ms
     - 937 KB

If the speed of the lexer matters, use ``ecs``. The numbers are from
:source:`tests/benchmark <tests/benchmark/README.md>`, which also says how to
repeat them.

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
