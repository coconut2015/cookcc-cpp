Members of the Generated Class
==============================

The generated base class has these members. Names that start with ``m_yy`` or
``yy_`` are internal and can change.

Input
-----

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - Member
     - Meaning
   * - ``yySetInput (std::istream&)``, ``yySetInput (std::string_view)``
     - Sets the input. It has to stay alive while it is read. With the option
       ``position``, a name for the input can follow.
   * - ``yyPushInput (...)``
     - Reads from another input, and keeps the current one for later. Takes the
       same arguments.
   * - ``yyPopInput ()``
     - Goes back to the input before the last ``yyPushInput ()``.
   * - ``yyInputStackSize ()``
     - The number of inputs kept.
   * - ``yySetBufferSize (n)``
     - The size of the buffer, 4096 by default. It grows for longer tokens.
   * - ``yyResetBuffer ()``
     - Drops what was read but not matched yet. With ``utf8 = true``, a character that was
       only read in part stays in the input.
   * - ``yyReset ()``
     - Starts over. The input stays.

Lexer
-----

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - Member
     - Meaning
   * - ``yyLex ()``
     - Returns the next token, ``0`` at the end of the input.
   * - ``yyText ()``
     - The text of the token, valid until the next ``yyLex ()``,
       ``yyPopInput ()`` or ``yySetBufferSize ()``. After the last two, call it again.
   * - ``yyText ("name")``
     - The text of a named group. Exists when a pattern has one.
   * - ``yyLength ()``
     - The length of the token, in bytes. After ``yyLess (n)``, it is ``n``.
   * - ``yyLess (n)``
     - Keeps ``n`` bytes of the token, and puts the rest back. Call it before
       ``yyPushInput ()``, ``yyPopInput ()`` and ``yyResetBuffer ()``.
   * - ``yyValue ()``
     - The value of the last token, a ``std::variant``. It is empty after a token
       without one, and at the end of the input. Exists when a token has a value and the
       class has no parser.
   * - ``yyTokenValue (token)``
     - The number of a token of the enum, as ``yyLex ()`` returns it.
   * - ``yyEcho ()``
     - Writes the text of the token to the standard output.
   * - ``yyBegin (state)``
     - Switches to a lexer state.
   * - ``yyPushLexerState (state)``, ``yyPopLexerState ()``
     - Switches to a state, and goes back.
   * - ``yyIsBOL ()``, ``yySetBOL (bol)``
     - Whether the token starts a line; whether the next one does. In an action,
       ``yySetBOL ()`` decides that, and not the end of the token.
   * - ``yyGetLineNumber ()``
     - The line of the token, in line mode.
   * - ``yyLine ()``, ``yyColumn ()``, ``yyOffset ()``
     - Where the token starts, with the option ``position``. See
       :doc:`../guide/positions`.
   * - ``yyEndLine ()``, ``yyEndColumn ()``, ``yyEndOffset ()``
     - The position right after the token, with that option.
   * - ``yyInputName ()``
     - The name of the input that the token starts in, with that option.

Parser
------

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - Member
     - Meaning
   * - ``yyParse ()``
     - Parses the input. Returns ``0``, ``1`` after a syntax error, the ``int`` value
       of the start symbol, or what a rule with ``value = false`` returned. See
       :ref:`values-int`.
   * - ``YYValue``, ``ASTNode``, ``ASTListNode``
     - The types of :ref:`values of lists and options <values-operators>`.
   * - ``yyGetErrorMessage (token)``
     - The message for a syntax error.
   * - ``yyGetExpectedTokens ()``
     - The numbers of the tokens that the parser can go on with.
   * - ``yyGetSymbolName (symbol)``
     - The name of a symbol as the grammar writes it.
   * - ``yyIsUnhandledTerminal (token)``
     - Whether no rule uses the token. ``false`` for 1, the ``error`` token.
   * - ``yyPeekLookahead ()``, ``yyPopLookahead ()``
     - The next token, after an error; drops it.
   * - ``yyClearError ()``
     - Ends the recovery, so that the next error is reported.
   * - ``yyGetCapturedTerminals (n)``
     - The captured tokens before symbol ``n`` of the rule.
   * - ``yyGetLine (n)``, ``yyGetColumn (n)``, ``yyGetOffset (n)``
     - Where symbol ``n`` of the rule starts, or the whole rule for ``0``, with the
       option ``position``. See :ref:`positions-parser`.
   * - ``yyGetEndLine (n)``, ``yyGetEndColumn (n)``, ``yyGetEndOffset (n)``
     - The position right after that symbol, with that option.
   * - ``yyGetInputName (n)``
     - The name of the input that it starts in, with that option.

Functions you can define
------------------------

Define these in the grammar class, and the generated code calls yours. They are
not virtual, so do not write ``override``. Like the actions, they have to be
``public`` or the class has to befriend its base.

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - Function
     - Called
   * - ``bool yyParseError (int token)``
     - On a syntax error. Return ``true`` to end the parse. See
       :doc:`../guide/error-recovery`.
   * - ``std::string yyGetTokenName (int token)``
     - For the name of a token in an error message, for example to translate it.
   * - ``std::string yyGetErrorMessage (int token)``
     - For the message of the default ``yyParseError ()``.
   * - ``bool yyWrap ()``
     - At the end of an input, with the option ``yywrap``. Return ``true`` if there
       is no more.
   * - ``int yyLex ()``
     - For the next token, in a class without ``lex`` tags.

Exceptions
----------

Exceptions from your actions pass through ``yyLex ()`` and ``yyParse ()``. The
generated code throws ``std::logic_error`` or a type derived from it when a function
is misused, such as ``yyPopInput ()`` without ``yyPushInput ()``.
