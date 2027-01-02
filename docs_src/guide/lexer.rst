Writing a Lexer
===============

A lexer splits its input into tokens. Each ``[[cookcc::lex]]`` tag gives a
member function a pattern, and the lexer calls the function when the pattern
matches. This one counts lines and words:

.. literalinclude:: ../../tests/docs/wordcount.hpp
   :language: cpp
   :start-at: #include "wordcount_lexer.hpp"

.. code-block:: cpp

   WordCount counter;
   counter.yySetInput (std::cin);
   counter.yyLex ();

How matching works
------------------

- The lexer takes the **longest** match.
- When several patterns match the same text, the one that comes **first** in the
  class wins. Put keywords such as ``while`` before ``[a-z]+``.
- Text that no pattern matches is copied to the standard output. End the class
  with a pattern such as ``.|\n`` to handle it yourself. CookCC warns when a
  state does not cover every character.

Patterns
--------

Patterns follow flex. The most common ones are:

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - Pattern
     - Matches
   * - ``while``
     - The text ``while``.
   * - ``'+'`` or ``"+"``
     - The text in the quotes, without special meaning.
   * - ``.``
     - Any character except ``\n``.
   * - ``[a-z_]``, ``[^a-z]``
     - A character in the set, or one that is not in it.
   * - ``\s``, ``\d``, ``\w``
     - White space (new lines too), a digit, a letter, digit or ``_``. ``\S``,
       ``\D`` and ``\W`` are the opposites.
   * - ``r*``, ``r+``, ``r?``, ``r{2,5}``
     - Repetitions of ``r``.
   * - ``r|s``, ``(r)``
     - Either ``r`` or ``s``; a group.
   * - ``{name}``
     - The shortcut ``name``; see below.
   * - ``^r``, ``r$``
     - ``r`` at the beginning or the end of a line.
   * - ``r/s``
     - ``r``, but only when ``s`` follows. ``s`` stays in the input.
   * - ``(?i:r)``
     - ``r`` in upper or lower case.
   * - ``(?<name>r)``
     - ``r`` as a named group; see `Named groups`_.
   * - ``<<EOF>>``
     - The end of the input.

CookCC's :cookcc:`Pattern Syntax <lexer/patterns>` page describes all of them. It
is written for Java, but the patterns are the same. Characters outside ASCII, such
as ``é`` or ``\u{1f600}``, need the option ``utf8 = true``; see `UTF-8 text`_.

``nocase = true`` in the tag ignores the case of the whole pattern:

.. code-block:: cpp

   [[cookcc::lex ("select", token = SELECT, nocase = true)]]
   void keyword () {}

Returning tokens
----------------

What an action returns, and whether its tag has a ``token``, decides what
happens after the match:

.. list-table::
   :header-rows: 1
   :widths: 25 25 50

   * - ``token =``
     - Return type
     - Result
   * - Yes
     - ``void``
     - ``yyLex ()`` returns the token, which has no value.
   * - Yes
     - Any other type, ``int`` too
     - ``yyLex ()`` returns the token, and the result is its value.
   * - No
     - ``void``
     - The lexer goes on with the next match.
   * - No
     - ``int``
     - ``yyLex ()`` returns the number. Use it for single characters, such as
       ``'('``, and for ``0``, the end of the input.
   * - No
     - The token enum
     - ``yyLex ()`` returns that token.

``token = $`` is the end of the input. The action of ``<<EOF>>`` has to end the
lexer, either with ``token = $`` or by returning ``0``; otherwise the lexer matches
``<<EOF>>`` forever.

This lexer has an action of each kind but the last:

.. literalinclude:: ../../tests/docs/tokens.hpp
   :language: cpp
   :start-at: class [[cookcc::option
   :end-before: // [loop]

With a parser, ``yyParse ()`` calls the lexer. Without one, call ``yyLex ()``
until it returns ``0``. ``yyValue ()`` is the value of the last token, a
``std::variant``, and ``yyTokenValue ()`` gives the number of a token:

.. literalinclude:: ../../tests/docs/tokens.hpp
   :language: cpp
   :start-after: // [loop]
   :end-before: // [loop end]

For ``f(x, 12) -> y`` it prints:

.. literalinclude:: ../../tests/docs/tokens.output
   :language: text

.. _lexer-text:

The text of a token
-------------------

``yyText ()`` returns a ``std::string_view`` into the lexer's buffer. It is valid
until the next call to ``yyLex ()``, so copy what you keep. ``yyPopInput ()`` and
``yySetBufferSize ()`` move the text too; call ``yyText ()`` again after them.

A value can be a ``std::string_view``, as in the example above, only when the
class has no parser. A parser usually reads the next token before it uses the
value of the last one, so cookcc-cpp reports an error for such a value. Return a
``std::string`` instead.

``yyLess (n)`` keeps the first ``n`` bytes of the match and puts the rest back into
the input.

States and shortcuts
--------------------

Patterns belong to lexer *states*, and only those of the current state are
active. The lexer starts in ``INITIAL``. The ``state`` argument names one state
or several, and ``yyBegin ()`` switches to another. This lexer copies C++ code
without its comments:

.. literalinclude:: ../../tests/docs/comments.hpp
   :language: cpp
   :start-at: class [[cookcc::option

- A state exists as soon as a tag names it. The generated class has a constant
  for each one. Always use the constants: their values depend on the table
  format. So a state cannot have the name of a C++ keyword, such as ``class``, or of
  a member of the generated class, such as ``yyEcho``.
- ``yyPushLexerState ()`` switches too, and ``yyPopLexerState ()`` goes back.
- Every state should have an ``<<EOF>>`` pattern, in case the input ends there.
- ``[[cookcc::shortcut]]`` names a pattern that others use in braces, such as
  ``{escape}``. It can be on any member function.
- ``yyEcho ()`` writes the text of the token to the standard output.

Named groups
------------

``(?<name>r)`` names a part of a pattern, and ``yyText ("name")`` returns the
text it matched:

.. literalinclude:: ../../tests/docs/settings.hpp
   :language: cpp
   :start-at: class [[cookcc::option

For ``height=25``, it prints ``height is 25``. If the pattern that matched has no
such group, ``yyText ("name")`` throws ``std::invalid_argument``.

CookCC has to be able to tell where the group starts and ends, and reports an
error when it cannot. See :cookcc:`Named groups <lexer/overview>` in its
documentation for the rules.

.. _lexer-utf8:

UTF-8 text
----------

By default, a pattern matches bytes. With the option ``utf8 = true``, it matches the
characters of UTF-8 text:

.. literalinclude:: ../../tests/docs/utf8names.hpp
   :language: cpp
   :start-at: class [[cookcc::option

For ``Zoë 東京 x``, it prints:

.. literalinclude:: ../../tests/docs/utf8names.output
   :language: text

- ``.``, sets, ranges and ``nocase`` work on whole characters. Write a character as it
  is, or as ``\u00e9`` or ``\u{1f600}``. ``\xE9`` in a pattern is the character ``é``, not a byte.
- ``yyText ()`` is UTF-8. ``yyLength ()``, ``yyLess (n)`` and ``yyOffset ()`` count bytes, and
  ``yyColumn ()`` counts characters. Do not let ``yyLess (n)`` cut a character in two.
- A byte order mark at the start of an input is skipped.
- No pattern matches a byte that is not part of a character, not even ``.``. The lexer
  writes such a byte to the standard output, as it does with other input that no pattern
  matches, and goes on.
- The input has to be UTF-8. Convert UTF-16 and other encodings before you give them to
  the lexer.
- A set with many separate ranges, such as all letters of Unicode, makes the tables large.
  It is better to match everything outside ASCII, as above, and check the characters in
  the action.
- Save the grammar file as UTF-8 if its patterns have characters outside ASCII, and give
  MSVC the option ``/utf-8``.

What Unicode support covers
~~~~~~~~~~~~~~~~~~~~~~~~~~~

With ``utf8 = true``, patterns can use every Unicode character, U+0000 to U+10FFFF, and
``nocase`` works for the letters of all scripts, not only ASCII.

``nocase`` compares one character with one character. It never matches one character with
two or more, even where Unicode has such a rule:

.. list-table::
   :header-rows: 1
   :widths: 30 35 35

   * - Pattern with ``nocase``
     - Matches
     - Does not match
   * - ``ß``
     - ``ß``, ``ẞ`` (U+1E9E)
     - ``ss``, ``SS``
   * - ``ss``
     - ``ss``, ``SS``, ``sS``, and with ``ſ`` (U+017F) for an ``s``
     - ``ß``, ``ẞ``
   * - ``ﬁ`` (U+FB01, one character)
     - ``ﬁ``
     - ``fi``, ``FI``
   * - ``σ``
     - ``σ``, ``Σ``, ``ς``
     -
   * - ``i``
     - ``i``, ``I``, ``İ`` (U+0130), ``ı`` (U+0131)
     - ``i`` followed by U+0307, as one token

Write both forms in the few patterns that need more: ``stra(ß|ss)e`` with ``nocase``
matches ``Straße``, ``STRAẞE`` and ``STRASSE``.

These are not supported:

- **Equivalent forms.** ``é`` can be one character (U+00E9) or an ``e`` followed by U+0301.
  They look the same, but a pattern matches only the form that it is written in, and ``.``
  matches one character, not a letter with its accents. Normalize the input before you
  give it to the lexer, or write both forms.
- **Rules of one language.** ``i`` and ``I`` match each other in Turkish text too.
- **Unicode properties**, such as ``\p{L}``. The named classes, such as ``[:alpha:]``, have
  only ASCII characters. With ``nocase``, they also have the characters that match one of
  their letters: ``[[:alpha:]]`` then matches ``ſ`` (U+017F) and the Kelvin sign (U+212A), but
  not ``é``.
- **Other encodings**, such as UTF-16. The input has to be UTF-8.

The case forms are in the tables, so the lexer needs no Unicode library and does not depend
on the locale. They come from the Java version that runs CookCC when you generate the lexer.
Java 8 does not know letters that got a second case after Unicode 6.2, such as the Georgian
capital letters. Use a newer Java if you need them. It does not change the table above.

Lines
-----

- The option ``line_mode = true`` is for interactive input: a ``\n`` always ends
  the match, so the lexer never waits for the next line before it has handled
  this one. ``yyGetLineNumber ()`` is then the line of the current token, counted
  from 1.
- ``yyIsBOL ()`` tells whether the current token starts a line. It needs a pattern
  with ``^``, or the option ``bol = true``.
- For the line and column of each token, use the option ``position = true``; see
  :doc:`positions`. The first example counts the lines itself, in the action that
  matches ``\n``.

More than one input
-------------------

``yyPushInput ()`` reads from another input, such as an included file, and
``yyPopInput ()`` goes back to where the last one stopped. Call ``yyPopInput ()``
in the action of ``<<EOF>>`` while ``yyInputStackSize ()`` is not 0.

With the option ``yywrap = true``, the lexer calls your function
``bool yyWrap ()`` at the end of each input. Return ``false`` after you set
another input with ``yySetInput ()`` or ``yyPopInput ()``, and ``true`` when there is
no more. The lexer reads ahead, so it can call ``yyWrap ()`` before the action of the
last token. A ``yySetBOL ()`` call in ``yyWrap ()`` says whether ``^`` matches at the
start of the new input.

If ``yyWrap ()`` calls ``yyBegin ()``, the first token of the new input is matched in the
new state, or ``<<EOF>>`` if there is no new input. The token that the lexer is reading
at that time keeps its state, also if it goes on in the new input. Its action runs
after ``yyWrap ()``, so a ``yyBegin ()`` call there replaces the state. If the token leaves
some of the old text, as with ``yyLess ()``, that text is matched in the new state.

If reading the input or ``yyWrap ()`` throws an exception, you can call ``yyLex ()`` again.
It goes on at the token that it was reading, in the same state, and ``^`` matches as if
nothing had happened. If you call ``yyBegin ()`` before that, the token is matched in the
state you set.
