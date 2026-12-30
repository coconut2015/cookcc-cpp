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

The time of an SQL lexer with 218 keywords for 34 MB of text, compiled with clang 22 and
``-O2``, and without ``long_tokens``. Less is better:

.. raw:: html
   :file: performance/table-formats.svg

.. list-table::
   :header-rows: 1
   :widths: 25 25 25 25

   * - Format
     - Source code and prose
     - SQL
     - Code and tables
   * - ``compressed``
     - 155.9 ms
     - 167.3 ms
     - 16 KB
   * - ``ecs``
     - 102.2 ms
     - 118.0 ms
     - 85 KB
   * - ``full``
     - 98.7 ms
     - 113.5 ms
     - 913 KB

If the speed of the lexer matters, use ``ecs``. :doc:`performance` has more numbers,
also for other lexer generators.

Long tokens
^^^^^^^^^^^

The option ``long_tokens``, on by default, makes the lexer faster for comments, strings and
long names, with every table format, but tokens of a few characters can take longer. Turn
it off with ``long_tokens = false`` only if nearly all tokens are short. See
:doc:`long-tokens`.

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
