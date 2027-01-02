Quick Start
===========

This page builds a calculator that reads one expression per line and prints its
value. The complete project is in :source:`examples/calculator
<examples/calculator>`; copy it to start your own.

The grammar
-----------

``calc.hpp`` holds the grammar class:

.. literalinclude:: ../../examples/calculator/calc.hpp
   :language: cpp

What the parts do:

- The class derives from ``CalcParser<Calc>``, which cookcc-cpp generates. The
  ``base`` option says its name.
- The ``output`` option names the generated header, relative to this file, and the
  file includes it. Here is :source:`what it looks like
  <examples/calculator/calc_parser.hpp>`.
- ``[[cookcc::tokens]]`` marks the enum with the tokens. ``left`` starts a group of
  tokens with the same associativity and precedence level: ``ADD`` and ``SUB`` are
  one, and ``MUL`` and ``DIV`` are another, which binds tighter.
- ``[[cookcc::lex]]`` gives a function a pattern. ``number ()`` returns the
  value of the token ``NUMBER``; ``skip ()`` returns nothing, so an operator has
  no value, and spaces are dropped.
- ``opChar ()`` has no ``token``, so the ``int`` it returns is the token
  itself. That is how ``'('``, ``')'`` and ``'\n'`` reach the parser.
- ``errorChar ()`` takes any other character, with the pattern ``.``, and reports
  it. Without such a pattern, CookCC copies the characters that no pattern matches
  to the standard output.
- ``[[cookcc::rule]]`` gives a function a grammar rule, and ``args`` says which
  symbols' values the function takes.
- The rule ``line : error '\n'`` lets the parser go on after a bad line.

The program
-----------

``main.cpp`` creates the parser, gives it an input and runs it:

.. literalinclude:: ../../examples/calculator/main.cpp
   :language: cpp

Without ``sync_with_stdio (false)``, ``std::cin`` is read one character at a
time.

The build
---------

.. literalinclude:: ../../examples/calculator/CMakeLists.txt
   :language: cmake

Configure the project with the place where cookcc-cpp is installed and the
CookCC jar, then build and run it:

.. code-block:: bash

   cmake -S . -B build -DCMAKE_PREFIX_PATH=<where cookcc-cpp is installed> -DCOOKCC_JAR=<cookcc jar>
   cmake --build build
   printf '1 + 2 * 3\n(4 - 1) / 3\n' | build/calc

.. code-block:: text

   7
   1

A line that is not an expression gives an error message, and the parser goes on
with the next one:

.. code-block:: text

   syntax error: unexpected ADD, expecting '\n', '(', a number or end of input

Next steps
----------

- :doc:`../guide/grammar-class` explains the class and its tags.
- :doc:`../build/cmake` explains ``cookcc_generate ()``.
