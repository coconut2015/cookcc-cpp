Values and Types
================

Each symbol can have a value: what its action returns. Any type works,
including those that can only be moved, such as ``std::unique_ptr``.

.. code-block:: cpp

   using NodePtr = std::unique_ptr<Node>;

   [[cookcc::rule (expr, "NUMBER")]]
   NodePtr leaf (long value) { return std::make_unique<Node> (value); }

   [[cookcc::rule (expr, "expr ADD expr", args = (1, 3))]]
   NodePtr add (NodePtr a, NodePtr b)
   {
       return std::make_unique<Node> ('+', std::move (a), std::move (b));
   }

The parser moves each value out of its stack into the parameter. A parameter can
be a value, a reference or a ``const`` reference. A reference is valid until the
function returns.

Types are checked when the parser is generated. A parameter must have the type
that the actions of its symbol return, with no conversions. The error is at the
rule, and names both places:

.. code-block:: text

   types.hpp:30:15: error: parameter 1 ('value') of 'a' takes 'int', but symbol 1 of the rule, NUMBER, is 'long' (types.hpp:8:15)

.. _values-int:

Ending the parse
----------------

``yyParse ()`` returns when it has read the whole input. To end it earlier, for
example for a command that stops the program, add ``value = false`` to a rule whose
function returns ``int``. The ``int`` is then not a value: the parse ends, and
``yyParse ()`` returns it:

.. code-block:: cpp

   [[cookcc::rule (line, "quit '\\n'")]]
   void line () {}

   [[cookcc::rule (quit, "QUIT", value = false)]]
   int quit () { return 2; }

The parser reads one more token before it calls the function of a rule. Here, that is
the ``'\n'``. With a single rule ``line : QUIT '\n'``, it would be the first token of
the next line, and a program that reads from a terminal would wait for it. Such a
program also needs the option ``line_mode = true``; without it, the lexer itself can
wait for more input before it returns the ``'\n'``.

Without ``value = false``, an ``int`` is a value like any other.

``yyParse ()`` returns:

- what a function with ``value = false`` returned;
- else ``1`` after a syntax error it could not recover from;
- else the value of the start symbol, if it is an ``int``;
- else ``0``.

.. _values-operators:

Values of lists and options
---------------------------

The operators of the right-hand side have values of three types, which a grammar
class can use by these names:

``YYValue``
   One value of any type, or none. It is a ``std::variant`` of
   ``std::monostate`` and the types that your actions return, so
   ``std::get``, ``std::get_if`` and ``std::visit`` work on it. ``empty ()`` tells
   whether there is no value.

``ASTNode``
   The values of several symbols in parentheses with ``?`` or ``|``. It has
   ``size ()``, ``empty ()``, ``[]``, and ``begin ()`` and ``end ()`` for loops.
   Each value is a ``YYValue``.

``ASTListNode``
   The values of a list. It derives from ``ASTNode``, so a parameter of type
   ``ASTNode`` takes a list too.

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - In the rule
     - Value
   * - ``X*``, ``X+``
     - An ``ASTListNode`` with the value of each ``X``.
   * - ``(X Y)*``, ``(X Y)+``
     - One ``ASTListNode`` with all the values in order: ``X``, ``Y``, ``X``, ``Y``.
   * - ``(X Y)``
     - The same as ``X Y``: parentheses without an operator group nothing, so each
       symbol has its own value.
   * - ``(X Y)?``
     - An ``ASTNode`` with the two values, or no value when they are missing. Take
       it as a ``YYValue``.
   * - ``(X Y | Z W)``
     - An ``ASTNode`` with the values of the part that matched.
   * - ``X?``, ``(X | Y)``
     - The value of the symbol. Take it as a ``YYValue``, since it can be missing
       or have several types.

For example, this rule adds up numbers after an optional name:

.. literalinclude:: ../../tests/docs/lists.hpp
   :language: cpp
   :start-after: // [rules]
   :end-before: // [rules end]
   :dedent: 4

The input ``a: 1 2 3; : 4 5;`` prints:

.. literalinclude:: ../../tests/docs/lists.output
   :language: text

With the option ``position``, a node also has the place of its text; see
:ref:`positions-nodes`.

The node classes have the names of CookCC's Java classes. They are in the header
``cookcc/ast.hpp``, which comes with cookcc-cpp, and the generated header includes it
if the grammar has lists or groups. ``cookcc_generate ()`` adds its directory to the
target. Without CMake, pass it to the compiler: ``-I <where cookcc-cpp is
installed>/include``.

If your program has an ``ASTNode`` class of its own, write its full name in such a
grammar class, such as ``::ASTNode`` or ``mylib::ASTNode``.

A parameter of type ``YYValue`` is also the way to take a symbol whose rules
return different types.
