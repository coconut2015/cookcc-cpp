Positions
=========

With the option ``position = true``, the generated code keeps the line, the column
and the offset of each token, symbol and node, for error messages, syntax trees and
editors. It is off by default, since it costs time for each token.
It needs ``lex`` tags: a class with its own ``yyLex ()`` has no positions.

Tokens
------

These functions tell where the current token is:

.. list-table::
   :header-rows: 1
   :widths: 35 65

   * - Function
     - Returns
   * - ``yyLine ()``, ``yyColumn ()``
     - The line and column of the first character. Both start at 1.
   * - ``yyOffset ()``
     - The number of bytes before the token in its input.
   * - ``yyEndLine ()``, ``yyEndColumn ()``, ``yyEndOffset ()``
     - The position right after the last character.
   * - ``yyInputName ()``
     - The name of the input, or an empty string.

For example, this action reports a character that no other pattern matches:

.. literalinclude:: ../../tests/docs/positions.hpp
   :language: cpp
   :start-after: // [other]
   :end-before: // [other end]
   :dedent: 4

- A column is one ``char``, so a tab is one column. With the option ``utf8 = true``, a
  column is one character, but offsets still count bytes. A byte order mark counts for the
  offset only.
- Only ``\n`` ends a line. In a file with DOS line endings, the ``\r`` is the last
  column of its line.
- Characters that trailing context or ``yyLess (n)`` gives back are not part of the
  token, so call ``yyLess (n)`` before the functions for the end.
- The position stays after ``yyLex ()`` returns, until the next call or ``yyReset ()``.
  Copy the name if you keep it longer.

.. _positions-inputs:

Names of inputs
---------------

Each input has its own positions, starting at line 1. To tell the inputs apart, give
them names with ``yySetInput (input, name)`` and ``yyPushInput (input, name)``:

.. code-block:: cpp

   std::ifstream file (path);
   parser.yySetInput (file, path);

``yyPopInput ()`` goes back to the name and the position of the input before. If an
action calls ``yyLess ()`` and one of these functions, ``yyLess ()`` has to come first.

``yyReset ()`` keeps the input and its name but does not rewind it, so set the input again
after it. Otherwise line 1 starts where the reading goes on.

``yyGetLineNumber ()``, of line mode, counts the lines of all inputs together instead.

.. _positions-parser:

Symbols of a rule
-----------------

In a rule function, ``yyGetLine (n)`` is the line of symbol ``n`` of the rule, counted
from 1 as in ``args``. ``0`` is the whole rule. This one reports the place of the
operator:

.. literalinclude:: ../../tests/docs/positions.hpp
   :language: cpp
   :start-after: // [rule]
   :end-before: // [rule end]
   :dedent: 4

.. list-table::
   :header-rows: 1
   :widths: 50 50

   * - Function
     - Returns
   * - ``yyGetLine (n)``, ``yyGetColumn (n)``, ``yyGetOffset (n)``
     - The position of the first character.
   * - ``yyGetEndLine (n)``, ``yyGetEndColumn (n)``, ``yyGetEndOffset (n)``
     - The position right after the last character.
   * - ``yyGetInputName (n)``
     - The name of the input that the symbol starts in.

They throw ``std::out_of_range`` if the rule has no symbol ``n``.

- A symbol with an empty rule is an empty spot right after the symbol before it.
  A rule starts at its first symbol that is not empty.
- The ``error`` token covers the text that the parser gave up on: the symbols it
  removed and the tokens it skipped right after them. It does not cover a token that
  ``yyParseError ()`` or an action removed with ``yyPopLookahead ()``. If it covers
  nothing, it is the empty spot where the unexpected token starts.
- If a symbol starts in one input and ends in another, its end is a position in the
  second one.
- Do not use ``yyLine ()`` and the other functions for tokens here. They are for the
  last token that was read, which is often the one after the rule.

The message for a :doc:`syntax error <error-recovery>` starts with the position. For
the input

.. literalinclude:: ../../tests/docs/positions.input
   :language: text

the example prints:

.. literalinclude:: ../../tests/docs/positions.output
   :language: text

If the input has a name, the message starts with it, as in ``sums.txt: line 3, column
5: syntax error``.

.. _positions-nodes:

Nodes
-----

The :ref:`nodes of lists and groups <values-operators>` have the position of their
text: ``getLine ()``, ``getColumn ()``, ``getOffset ()``, ``getEndLine ()``,
``getEndColumn ()``, ``getEndOffset ()`` and ``getInputName ()``. Without the option, the
numbers are 0 and the name is empty.

The classes of your own syntax tree can get the same functions from ``cookcc::AST``, in
the header ``cookcc/ast.hpp``. Set the position in the rule function:

.. code-block:: cpp

   node.setPosition (yyGetInputName (0), yyGetLine (0), yyGetColumn (0), yyGetOffset (0),
                     yyGetEndLine (0), yyGetEndColumn (0), yyGetEndOffset (0));
