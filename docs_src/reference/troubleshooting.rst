Troubleshooting
===============

If your problem is not listed here, open an `issue
<https://github.com/coconut2015/cookcc-cpp/issues>`__.

The compiler cannot find the generated header
---------------------------------------------

The header does not exist until cookcc-cpp has run. In CMake, check that the
target in ``cookcc_generate ()`` is the one that includes the grammar, or a library
that it links. An editor shows the same error until the first build.

The compiler cannot find cookcc/ast.hpp
---------------------------------------

A grammar with lists or groups needs this header of cookcc-cpp; see
:ref:`values-operators`. ``cookcc_generate ()`` takes care of it. Without CMake, add
``-I <where cookcc-cpp is installed>/include`` to the compiler flags.

The compiler warns about unknown attributes
-------------------------------------------

See :ref:`compiler-warnings`.

A type or macro is unknown when the header is generated
-------------------------------------------------------

The tool needs the same flags as the compiler. ``cookcc_generate ()`` takes the
include directories and macros of the target. Pass others, such as those from
``CMAKE_CXX_FLAGS``, in ``FLAGS``. On the command line, add them after the file name.

An action is private
--------------------

The base class calls the actions. Make them ``public``, or add
``friend class CalcParser<Calc>;`` with the names of your classes.

The parse ends after the first rule
-----------------------------------

Its tag has ``value = false``, which ends the parse. Leave it out to make the ``int``
that the function returns a value; see :ref:`values-int`.

A value of type std::string_view is an error
--------------------------------------------

The text of a token can change before the parser uses the value. Return
``std::string (yyText ())``; see :ref:`lexer-text`.

The lexer never stops
---------------------

The action of ``<<EOF>>`` has to end the lexer: use ``token = $``, or return ``0``.

The program waits for more input
--------------------------------

For input from a terminal, use the option ``line_mode = true``. A grammar whose
start rule is complete still waits for the end of the input, unless a rule with
``value = false`` ends the parse; see :ref:`values-int`.

A pattern with a slash is an error
----------------------------------

``/`` is the operator for trailing context. Write ``'/'``, ``"/"`` or ``[/]`` for the
character.

CookCC warns that states do not cover all characters or have no ``<<EOF>>``
---------------------------------------------------------------------------

The first warning lists the states that lack a pattern for some characters, and the
second the states that lack an ``<<EOF>>`` pattern. CookCC adds a default rule to
each of them, which copies the other characters to the standard output and ends at
the end of the input. Give each state an ``<<EOF>>`` pattern, and patterns for every
character, such as ``.|\n``, which can report a character as an error.
