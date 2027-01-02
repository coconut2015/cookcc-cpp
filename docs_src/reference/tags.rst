Tags and Options
================

Tags
----

.. list-table::
   :header-rows: 1
   :widths: 30 25 45

   * - Tag
     - Goes on
     - Meaning
   * - ``option (...)``
     - The grammar class
     - The options below.
   * - ``lex (pattern)``
     - A member function
     - Calls the function when the pattern matches. Also takes ``token``,
       ``state`` and ``nocase``. See :doc:`../guide/lexer`.
   * - ``rule (lhs, rhs)``
     - A member function
     - Calls the function when the rule matches. Also takes ``args`` and
       ``precedence``. See :doc:`../guide/parser`.
   * - ``tokens``
     - The token enum
     - Marks the enum with the tokens. A class has at most one.
   * - ``left``, ``right``, ``nonassoc``
     - An enumerator
     - Starts a group of tokens with this associativity and the same precedence level.
   * - ``token_name (name)``
     - An enumerator
     - The name of the token in error messages.
   * - ``shortcut (name, pattern)``
     - A member function
     - Names a pattern, for use as ``{name}``.
   * - ``ignore (list, capture)``
     - A member function
     - Drops tokens before the parser sees them.

Each tag is written as ``[[cookcc::name (...)]]``. The arguments shown can be given by
position or by name: ``lex (pattern = "[0-9]+", token = NUMBER)`` works too.

Arguments of lex
~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 80

   * - Argument
     - Meaning
   * - ``pattern``
     - The pattern, a string.
   * - ``token``
     - The token to return: an enumerator, or ``$`` for the end of the input. What
       the action returns, of any type, ``int`` too, is the token's value.
   * - ``state``
     - The lexer states of the pattern, as in ``"INITIAL,COMMENT"``. The default is
       ``INITIAL``.
   * - ``nocase``
     - ``true`` to ignore the case of letters.

Arguments of rule
~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 80

   * - Argument
     - Meaning
   * - ``lhs``
     - The left-hand side, a name.
   * - ``rhs``
     - The right-hand side, a string.
   * - ``args``
     - The positions of the symbols whose values the function takes, such as ``2``
       or ``(1, 3)``.
   * - ``precedence``
     - The token whose precedence the rule has.
   * - ``value``
     - Only for a function that returns ``int``. ``true``, the default, makes the
       ``int`` the value of the left-hand side. ``false`` ends the parse, and
       ``yyParse ()`` returns the ``int``. See :ref:`values-int`.

Options
-------

The arguments of ``[[cookcc::option (...)]]`` are always named:

.. list-table::
   :header-rows: 1
   :widths: 22 18 60

   * - Option
     - Default
     - Meaning
   * - ``base``
     -
     - The name of the generated base class. Required.
   * - ``output``
     -
     - The header to generate, relative to the grammar file. Required.
   * - ``start``
     - The first rule's
     - The start symbol of the grammar.
   * - ``lexer_table``
     - ``compressed``
     - ``full``, ``ecs`` or ``compressed``. See :doc:`table-formats`.
   * - ``parser_table``
     - ``compressed``
     - ``ecs`` or ``compressed``.
   * - ``recovery``
     - ``true``
     - ``false`` ends the parse at the first syntax error, without a message.
   * - ``line_mode``
     - ``false``
     - A ``\n`` always ends the match. For interactive input.
   * - ``bol``
     - ``false``
     - Keeps track of the beginning of a line even when no pattern uses ``^``.
   * - ``long_tokens``
     - ``true``
     - Makes the lexer faster for comments, strings and names from about 8 characters,
       but shorter tokens can be slower. See :doc:`long-tokens`.
   * - ``position``
     - ``false``
     - Keeps the line, column and offset of tokens, symbols and nodes. See
       :doc:`../guide/positions`.
   * - ``utf8``
     - ``false``
     - Matches the characters of UTF-8 text, and not bytes. See :ref:`lexer-utf8`.
   * - ``yywrap``
     - ``false``
     - Calls ``yyWrap ()`` at the end of each input.
   * - ``warn_backup``
     - ``false``
     - Warns about patterns that make the lexer back up, which costs some speed.

Names are written as they are, and the rest as strings or ``true`` and ``false``:

.. code-block:: cpp

   class [[cookcc::option (base = CalcParser, output = "calc_parser.hpp", start = program,
                           lexer_table = "ecs", recovery = false)]]
   Calc
