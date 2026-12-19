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

Returning int ends the parse
----------------------------

A rule function that returns ``int`` ends the parse, and ``yyParse ()`` returns that
number. This is for the start rule, or for a command that stops the program:

.. code-block:: cpp

   [[cookcc::rule (program, "statements QUIT")]]
   int quit () { return 2; }

So ``int`` cannot be the type of a value in a rule. Use another type, such as
``long``, also for the tokens.

Without such a function, ``yyParse ()`` returns ``0`` when it has read the whole
input, and ``1`` after a syntax error it could not recover from.

.. _values-operators:

Values of lists and options
---------------------------

The operators of the right-hand side have values of two types that are members of
the generated class:

``YYValue``
   One value of any type, or none. It is a ``std::variant`` of
   ``std::monostate`` and the types that your actions return, so
   ``std::get``, ``std::get_if`` and ``std::visit`` work on it. ``empty ()`` tells
   whether there is no value.

``YYNode``
   A list of ``YYValue``, with ``size ()``, ``empty ()``, ``[]`` and ``begin ()`` and
   ``end ()`` for loops.

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - In the rule
     - Value
   * - ``X*``, ``X+``
     - A ``YYNode`` with the value of each ``X``.
   * - ``(X Y)*``, ``(X Y)+``
     - One ``YYNode`` with all the values in order: ``X``, ``Y``, ``X``, ``Y``.
   * - ``(X Y)``
     - A ``YYNode`` with the two values.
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

A parameter of type ``YYValue`` is also the way to take a symbol whose rules
return different types.
