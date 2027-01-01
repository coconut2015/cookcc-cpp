CMake
=====

``cookcc_generate ()`` makes the generated header a part of the build:

.. code-block:: cmake

   cmake_minimum_required (VERSION 3.20)
   project (calculator LANGUAGES CXX)

   find_package (cookcc-cpp REQUIRED)

   add_executable (calc main.cpp)
   cookcc_generate (TARGET calc GRAMMAR calc.hpp)

Configure with ``-DCMAKE_PREFIX_PATH=<where cookcc-cpp is installed>`` and
``-DCOOKCC_JAR=<the CookCC jar>``. ``COOKCC_JAR`` can also be an environment
variable.

The grammar class :ref:`names the header <cmake-output>`. The header is generated before
the target is compiled, and again when the
grammar, the flags, the tool or the jar changes. When the new header is the same
as the old one, nothing is compiled again.

The function also adds the directory of ``cookcc/ast.hpp`` to the target, a header that
grammars with :ref:`lists and groups <values-operators>` need.

Arguments
---------

.. list-table::
   :header-rows: 1
   :widths: 20 80

   * - Argument
     - Meaning
   * - ``TARGET``
     - The executable or library that uses the grammar. Its include directories,
       macros and ``CXX_STANDARD`` are used to read the grammar. They can be set
       before or after the call.
   * - ``GRAMMAR``
     - The file with the grammar class. It has to ``#include`` the generated header
       itself, since a build never changes it.
   * - ``SOURCES``
     - The source files that include the grammar. The :ref:`flag for unknown
       attributes <compiler-warnings>` is then added to these files only. Without
       ``SOURCES``, the whole target gets it.
   * - ``DEPENDS``
     - Other files that change the grammar, such as a header with a macro or a
       type it uses.
   * - ``LEXER_TABLE``, ``PARSER_TABLE``
     - The :doc:`table formats <../reference/table-formats>`. They win over the
       options of the class.
   * - ``LONG_TOKENS``
     - ``ON`` or ``OFF``: whether the lexer is made :doc:`faster for long tokens
       <../reference/long-tokens>`. It wins over the option of the class.
   * - ``FLAGS``
     - More compiler flags for reading the grammar.

``TARGET`` and ``GRAMMAR`` are required.

.. _cmake-output:

Where the header goes
---------------------

The ``output`` option of the grammar class names the header, relative to the grammar
file:

.. code-block:: cpp

   class [[cookcc::option (base = CalcParser, output = "calc_parser.hpp")]]
   Calc

So the build writes ``calc_parser.hpp`` next to ``calc.hpp``, in the source directory.
You can commit it, or add it to ``.gitignore``. Like other generated files, it is
deleted by the ``clean`` target and written again by the next build.

CMake looks for the option in the text of the file, so write the name there as a plain
string, without a macro, a prefix such as ``R`` or an escape such as ``\x2e``. It takes
the first one, even one that ``#if 0`` leaves out, so remove old grammar classes instead of
leaving them out that way.

Using one grammar in several targets
------------------------------------

Only one call can generate a header. When several targets need the same grammar,
such as a program and its tests, put it in a library and link that:

.. code-block:: cmake

   add_library (calc_grammar INTERFACE)
   target_include_directories (calc_grammar INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
   cookcc_generate (TARGET calc_grammar GRAMMAR calc.hpp)

   target_link_libraries (calc PRIVATE calc_grammar)
   target_link_libraries (calc_test PRIVATE calc_grammar)

Building the tool with your project
-----------------------------------

Instead of ``find_package ()``, a project can build cookcc-cpp itself with
``add_subdirectory ()`` or ``FetchContent``. ``cookcc_generate ()`` is the same. The
build then needs libclang; see :doc:`../getting-started/installation`.
