Syntax Errors
=============

When a token fits nowhere, the parser reports a syntax error. Then it either
recovers and goes on, or ends with ``yyParse ()`` returning ``1``.

Messages
--------

By default the message goes to the standard error:

.. code-block:: text

   syntax error: unexpected ADD, expecting '\n', '(', a number or end of input

With the option ``position``, the message starts with the place of the unexpected
token, such as ``line 3, column 14:``; see :doc:`positions`.

The expected tokens are left out when there are more than five.
``[[cookcc::token_name]]`` gives a token the name that the message shows:

.. code-block:: cpp

   NUMBER [[cookcc::token_name ("a number")]]

After the message, the parser tries to recover. It ends the parse instead when no
rule uses the token at all, such as a stray ``?``.

To report errors in another way, define ``yyParseError ()`` in the class. Return
``true`` to end the parse, and ``false`` to recover. ``yyGetErrorMessage ()`` returns
the message above, and ``yyGetExpectedTokens ()`` the numbers of the expected
tokens.

Recovering
----------

A rule with the ``error`` token says where the parser can go on. It drops what it
has read of the broken part, then skips tokens until it finds one that can follow
``error``. In this calculator that is the end of the line:

.. literalinclude:: ../../tests/docs/recover.hpp
   :language: cpp
   :start-after: // [rules]
   :end-before: // [rules end]
   :dedent: 4

With this input:

.. literalinclude:: ../../tests/docs/recover.input
   :language: text

it prints:

.. literalinclude:: ../../tests/docs/recover.output
   :language: text

After a rule that ends with ``error``, the token that caused the error is still the
next one. If it is an error again at the same place, the parser reports it and
skips it. ``yyParseError ()`` is called each time; the default one prints the message
once.

A lexer can start the recovery itself: return 1, the number of the ``error`` token.
The parser calls ``yyParseError ()`` for it, as for any other error. The parser also
uses 2 to 4 itself. If a lexer returns one of these, such as the character
``\x02``, it is a token that no rule uses.

Without a rule that has ``error``, the parser ends at the first one.

These functions help in the action of a rule that ends with ``error``:

``yyPeekLookahead ()``
   The next token, with its ``token`` and ``value``. It is the one that caused
   the error, unless the parser had to skip some.

``yyPopLookahead ()``
   Drops that token. Call it at most once. ``yyParseError ()`` can call it too. The
   end of the input is never dropped.

Turning recovery off
--------------------

With the option ``recovery = false``, the parser ends at the first error. It prints
no message and does not call ``yyParseError ()``. The generated parser is
smaller. Use it when the program only has to know whether the input is valid.
