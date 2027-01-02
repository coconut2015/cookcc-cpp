The Grammar Class
=================

A grammar is one C++ class. Its member functions are the actions, and attributes
in the ``cookcc`` namespace, called *tags* here, say when each one is called:

.. code-block:: cpp

   #include "calc_parser.hpp"

   class [[cookcc::option (base = CalcParser, output = "calc_parser.hpp")]]
   Calc : public CalcParser<Calc>
   {
   public:
       enum class [[cookcc::tokens]]
       Token { NUMBER, NAME };

       [[cookcc::lex ("[0-9]+", token = NUMBER)]]
       long number () { return std::stol (std::string (yyText ())); }

       // ...
   };

- ``base`` names the base class to generate. It is a template that takes the
  grammar class as its argument, so that it can call your functions directly,
  without virtual functions.
- ``output`` names the header to generate, relative to the file with the class.
  That file has to include it.
- A class with ``lex`` tags gets a lexer, and one with ``rule`` tags gets a
  parser. A class with both gets both. A class with only ``rule`` tags defines
  its own ``int yyLex ()``.
- The base class calls the actions, so they have to be ``public``, or the class
  has to befriend its base: ``friend class CalcParser<Calc>;``.
- A file holds one grammar class. The class cannot be a template, but it can be
  in a namespace or inside another class.

:doc:`../reference/tags` lists all tags and options.

Where tags go
-------------

A tag on a function comes before its declaration inside the class, and a function
can have several. A tag on a class or an enum comes after the ``class`` or
``enum class`` keyword, and one on an enumerator comes after its name. C++ does
not allow the other orders:

.. code-block:: cpp

   class [[cookcc::option (base = CalcParser, output = "calc_parser.hpp")]]
   Calc : public CalcParser<Calc>

   enum class [[cookcc::tokens]]
   Token
   {
       NUMBER [[cookcc::token_name ("a number")]]
   };

cookcc-cpp reads the tags from the source text. It does not expand macros inside
a tag, and a tag that a macro writes is an error.

Writing strings in tags
-----------------------

Patterns and rules are C++ string literals, so C++ reads the backslashes first.
A raw string avoids doubling them. These two are the same pattern:

.. code-block:: cpp

   [[cookcc::lex ("\\\\[a-z]+")]]
   [[cookcc::lex (R"(\\[a-z]+)")]]

If the pattern contains ``)"``, give the raw string a delimiter, as in
``R"p("("[0-9]+")")p"``.

Characters outside ASCII in a pattern need the option ``utf8 = true``; see
:ref:`lexer-utf8`. Without it, match their UTF-8 bytes, as in ``R"(\xC3\xA9)"`` for ``é``.

.. _compiler-warnings:

Compiler warnings
-----------------

Compilers ignore attributes they do not know, but warn about them. The
:doc:`CMake function <../build/cmake>` turns the warning off. Otherwise, use:

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - Compiler
     - Flag
   * - Clang, Apple Clang
     - ``-Wno-unknown-attributes``
   * - GCC 12 and later
     - ``-Wno-attributes=cookcc::``
   * - GCC before 12
     - ``-Wno-attributes``
   * - MSVC
     - ``/wd5030``

Using the class
---------------

The class is an ordinary object. Give it an input, then call ``yyParse ()``, or
``yyLex ()`` if it has no parser:

.. code-block:: cpp

   Calc calc;
   calc.yySetInput (std::string_view (text));
   int result = calc.yyParse ();

``yySetInput ()`` takes a ``std::istream`` or a ``std::string_view``. Both have to
stay alive while they are read. The generated code has no global state, so any
number of objects can be used at the same time.
