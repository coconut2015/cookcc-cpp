cookcc-cpp
==========

cookcc-cpp generates lexers and LALR(1) parsers for C++. It is the C++ front
end of `CookCC <https://coconut2015.github.io/cookcc/>`__: patterns and grammar
rules are attributes on the member functions that act on them, so the grammar
is an ordinary C++ class.

.. code-block:: cpp

   [[cookcc::lex ("[0-9]+", token = NUMBER)]]
   long number () { return std::stol (std::string (yyText ())); }

   [[cookcc::rule (expr, "expr ADD expr", args = (1, 3))]]
   long add (long a, long b) { return a + b; }

**The grammar is your code.**
   Actions are member functions with typed parameters and return values. There
   are no ``$1`` and ``$$`` placeholders, and the types are checked when the
   parser is generated.

**Headers only, no library.**
   The tool writes a single C++17 header with the tables, the lexer and the
   parser. Your program needs nothing else, except for lists and groups in
   rules: their values are in a small header that comes with cookcc-cpp.

**Part of the build.**
   One call of a CMake function generates the header and keeps it up to date.

How it works
------------

#. cookcc-cpp reads the grammar class with Clang (libclang), so it sees the
   same types as your compiler.
#. CookCC, a Java program, computes the lexer and parser tables.
#. cookcc-cpp writes the header: a class template that your grammar class
   derives from.

Java and Clang are needed to generate the header, not to compile or run it.

Status
------

The documentation is for version |version|, which is in development. There is
no release yet. These CookCC features are not available in C++ so far: Unicode
lexers, positions of tokens and nodes, and debug output.

cookcc-cpp is licensed under the `Apache License 2.0
<https://www.apache.org/licenses/LICENSE-2.0>`__.

.. toctree::
   :maxdepth: 2
   :caption: Getting Started
   :hidden:

   getting-started/installation
   getting-started/quick-start

.. toctree::
   :maxdepth: 2
   :caption: Guide
   :hidden:

   guide/grammar-class
   guide/lexer
   guide/parser
   guide/values
   guide/error-recovery

.. toctree::
   :maxdepth: 2
   :caption: Build Integration
   :hidden:

   build/cmake
   build/command-line

.. toctree::
   :maxdepth: 2
   :caption: Reference
   :hidden:

   reference/tags
   reference/members
   reference/table-formats
   reference/long-tokens
   reference/performance
   reference/troubleshooting

.. toctree::
   :maxdepth: 1
   :caption: Project
   :hidden:

   GitHub repository <https://github.com/coconut2015/cookcc-cpp>
   CookCC documentation <https://coconut2015.github.io/cookcc/dev/>

Where to go next
----------------

- New here? Start with :doc:`getting-started/installation` and the
  :doc:`getting-started/quick-start`.
- Writing a grammar? Read :doc:`guide/grammar-class`, then :doc:`guide/lexer`
  and :doc:`guide/parser`.
- Looking something up? See :doc:`reference/tags` and :doc:`reference/members`.
- Something not working? See :doc:`reference/troubleshooting`.
