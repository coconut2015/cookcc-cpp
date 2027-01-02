Writing a Parser
================

CookCC generates `LALR(1) <https://en.wikipedia.org/wiki/LALR_parser>`__
parsers, the same kind as yacc and bison. Each ``[[cookcc::rule]]`` tag gives a
member function a grammar rule, and the parser calls the function when it has
matched the whole rule:

.. code-block:: cpp

   [[cookcc::rule (stmt, "NAME '=' expr ';'", args = (1, 3))]]
   void assign (const std::string& name, long value) { m_variables[name] = value; }

The first argument is the left-hand side, the second the right-hand side:

- Names in the token enum are tokens. Every other name is a nonterminal, which
  needs at least one rule of its own.
- ``';'`` is the token of one character. A lexer action without ``token`` returns
  it as an ``int``.
- ``""`` is an empty right-hand side.
- ``error`` is the token for :doc:`error recovery <error-recovery>`.
- The start symbol is the left-hand side of the first rule, unless the option
  ``start`` names another.

A function can have several rules. They can even have different left-hand sides,
when the same code fits all of them.

Arguments
---------

``args`` lists the positions, from 1, of the symbols whose values the function
takes. Write one number, as in ``args = 2``, or several, as in ``args = (1, 3)``.
Without ``args``, the function gets the values of the first symbols, as many as it
has parameters.

:doc:`values` explains the types.

Operators
---------

The right-hand side can use these operators, which save writing helper rules:

.. list-table::
   :header-rows: 1
   :widths: 20 80

   * - Operator
     - Meaning
   * - ``X?``
     - ``X`` is optional.
   * - ``X+``
     - One or more ``X``.
   * - ``X*``
     - Zero or more ``X``.
   * - ``(X Y)``
     - A group, usually so that another operator applies to all of it.
   * - ``(X | Y)``
     - Either ``X`` or ``Y``.

See :ref:`values-operators` for the values they give.

Alternatives do not need the parentheses: ``"A B | C"`` is the same as ``"(A B | C)"``.
Unlike in yacc, ``|`` does not start another rule. All the alternatives together are one
symbol, so there is only one value for the function to take. To give each alternative
its own values, write a tag for each:

.. code-block:: cpp

   [[cookcc::rule (pair, "NAME NUMBER")]]
   void both (std::string name, long value);

   [[cookcc::rule (pair, "NUMBER")]]
   void onlyNumber (long value);

Precedence
----------

A rule such as ``expr : expr ADD expr`` is ambiguous: ``1 + 2 + 3`` could be
grouped in two ways. The tags on the tokens settle that, as ``%left`` and
``%right`` do in yacc:

.. code-block:: cpp

   enum class [[cookcc::tokens]]
   Token
   {
       NUMBER, NAME,
       ADD [[cookcc::left]], SUB,
       MUL [[cookcc::left]], DIV,
       UMINUS [[cookcc::nonassoc]]
   };

- ``left``, ``right`` or ``nonassoc`` on an enumerator starts a group. The group goes
  up to the next such tag, and all of its tokens have the same associativity and the
  same precedence level. Here ``ADD`` and ``SUB`` are a group, and both are ``left``.
- Later groups have a higher precedence: they bind tighter.
- With ``left``, ``1 - 2 - 3`` is ``(1 - 2) - 3``. With ``right``, it is
  ``1 - (2 - 3)``. With ``nonassoc``, it is a syntax error.
- Enumerators before the first tag have no precedence.

A rule has the precedence of its last token. ``precedence`` names another token
for it, which does not have to appear in any rule:

.. code-block:: cpp

   [[cookcc::rule (expr, "SUB expr", precedence = UMINUS, args = 2)]]
   long negate (long value) { return -value; }

Only tokens of the enum can have a precedence. For operators, use named tokens
such as ``ADD``, not ``'+'``.

An ``if`` with an optional ``else`` is ambiguous too. In ``if (a) if (b) x; else y;``,
the ``else`` could belong to either ``if``. The parser gives it to the nearest one, but
with a warning about the conflict. To say that this is what you want, give ``ELSE`` a higher
precedence than the rule without ``else``. That rule gets its precedence from a token that
is only there for this, here ``IFX``:

.. code-block:: cpp

   enum class [[cookcc::tokens]]
   Token
   {
       NUMBER, NAME, IF,
       IFX [[cookcc::nonassoc]],
       ELSE [[cookcc::nonassoc]]
   };

   [[cookcc::rule (stmt, "IF '(' expr ')' stmt", precedence = IFX)]]
   void ifThen () {}

   [[cookcc::rule (stmt, "IF '(' expr ')' stmt ELSE stmt")]]
   void ifElse () {}

In yacc, ``ELSE`` can be in ``%token`` first and in ``%nonassoc`` later. An enum has each
token only once, so ``ELSE`` is not with the plain tokens at the start, but where it gets
its precedence. ``IF`` does not need one.

When precedence does not settle a conflict, the parser shifts, and CookCC prints
a warning with the rules. See :cookcc:`Parser Overview <parser/overview>` in
CookCC's documentation for how to read it.

Ignoring tokens
---------------

``[[cookcc::ignore]]`` drops tokens before the parser sees them, such as spaces and
comments that the lexer returns for other uses. It can be on any member function:

.. code-block:: cpp

   [[cookcc::ignore (list = "SPACE COMMENT", capture = "COMMENT")]]

``list`` drops the tokens. ``capture`` keeps them aside, and
``yyGetCapturedTerminals (n)`` returns those that came right before symbol ``n`` of
the rule, which has to be a token. Each one has a ``token`` and a ``value``. A token
in ``capture`` has to be in ``list`` too.

A parser without a lexer
------------------------

A class with ``rule`` tags but no ``lex`` tags defines its own ``yyLex ()``. It
returns the next token, and ``0`` at the end of the input:

.. code-block:: cpp

   int yyLex ()
   {
       if (m_at == m_text.size ())
       {
           return 0;
       }
       char c = m_text[m_at++];
       return c >= 'a' && c <= 'z' ? yyTokenValue (Token::WORD) : c;
   }

Tokens have no values in such a parser.

Parsing again
-------------

``yyReset ()`` puts the lexer and the parser back to the start, for example after
a syntax error. The input stays the same, so call ``yySetInput ()`` as well for
another one.
