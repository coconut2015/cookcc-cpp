The Option long_tokens
======================

The option ``long_tokens`` makes the lexer faster for long tokens, such as comments,
strings and long names. The lexer finds the same tokens. It is on by default, as most
lexers gain from it. Tokens of a few characters can take a little longer, and this page
helps you to decide whether to turn it off:

.. code-block:: cpp

   class [[cookcc::option (base = MyLexer, output = "my_lexer.hpp", lexer_table = "ecs",
                           long_tokens = false)]]
   My

On the command line, ``--no-long-tokens`` turns it off, and ``--long-tokens`` on, whatever
the class says. In CMake, ``LONG_TOKENS ON`` or ``LONG_TOKENS OFF`` in
:doc:`cookcc_generate () <../build/cmake>` does the same.

Should I keep it on?
--------------------

.. list-table::
   :header-rows: 1
   :widths: 46 14 40

   * - Your lexer
     - Keep it on?
     - Measured
   * - Reads source code, with each comment and string as one token
     - Yes
     - 19 to 76% faster on C, C++ and Java files
   * - Reads data with many strings, such as JSON
     - Yes
     - 21 to 70% faster with ``ecs`` and ``full``, and 2 to 37% with ``compressed``
   * - Reads mostly long text, such as large comments or strings
     - Yes
     - 2.2 to 3.9 times as fast, with a token every 49 characters
   * - Splits all of its text into words and signs
     - Yes, or measure it
     - 2% slower to 13% faster, with a token every 2.7 characters
   * - Takes only a small part of the run time of your program
     - Either way
     - The difference will hardly show

What counts is how much of the *text* is in long tokens, not how many tokens are long. In
the C files, only 17% of the tokens have 8 characters or more, but 80% of the text is in
them.

How long is long?
-----------------

The option pays off from about 8 characters, and at about 32 the lexer is twice as fast.
Tokens of 4 characters can be up to 5% slower. This is the change of the speed for texts
of names or strings, each followed by a space, on an Intel computer. Each range is from
the smallest to the largest change with clang, gcc and MSVC. Blue is faster, and red
slower:

.. raw:: html
   :file: performance/long-tokens/lengths.svg

.. list-table::
   :header-rows: 1
   :widths: 25 25 25 25

   * - Chars in a token
     - ``full``
     - ``ecs``
     - ``compressed``
   * - 4
     - -3% to +2%
     - -2% to +1%
     - -5% to 0%
   * - 6
     - -4% to +10%
     - -4% to +26%
     - +2% to +12%
   * - 8
     - +11% to +20%
     - +22% to +36%
     - +26% to +30%
   * - 12
     - +36% to +42%
     - +36% to +46%
     - +52% to +68%
   * - 16
     - +53% to +69%
     - +52% to +62%
     - +62% to +90%
   * - 24
     - +91% to +103%
     - +73% to +87%
     - +81% to +126%
   * - 32
     - +127% to +144%
     - +88% to +112%
     - +89% to +156%
   * - 64
     - +211% to +243%
     - +145% to +171%
     - +131% to +217%

The lengths are averages, and varied by up to a quarter.

What it costs
-------------

- **Speed on short tokens.** If all tokens have about 4 characters, the lexer can be up to
  5% slower. On the text that was split into words, only ``ecs`` on the Mac was slower, by
  2%, and only if the actions just returned their token.
- **Size.** Hardly any: at most 1 KB more in the program. The tables stay the same, and
  the header has about 65 lines more.

How it works
------------

Without the option, the lexer looks up the next state for each character, and has to wait
for that state before it can look up the next character. But inside a comment, a string or
a name, most characters lead back to the same state.

With the option, the lexer reads 4 characters as before. Then a second loop skips all
characters that keep the lexer in the same state. It already knows the state, so the
processor can work on several characters at once. At the first character that leads
elsewhere, or ends the token, the first loop goes on, again for up to 4 characters.

The second loop costs a little each time it starts. For a token of 4 characters it starts
but has nothing to skip, so such tokens can be slower.

So the option helps if a pattern repeats a set of characters:

- ``[a-z_]+`` and ``[^"\\\n]*`` stay in one state, so they gain.
- A long keyword gains nothing, and can be a little slower, as each of its characters
  leads to another state.
- A lexer that reads a comment with ``.``, one character at a time, gains nothing either.
  ``[^*\n]+`` reads long pieces of it, which is faster even without the option.

Measurements
------------

:doc:`performance` says how these were measured, and compares cookcc-cpp with other
lexer generators. The text was in memory. In these tables, each action had code of its
own. If the actions only return their token, the changes are similar. The largest loss
was then 4%, with ``ecs`` on the Mac, for SQL with short tokens.

Real files
^^^^^^^^^^

Each comment, string and run of spaces is one token. The change of the speed on the Intel
computer:

.. raw:: html
   :file: performance/long-tokens/real-files.svg

From the smallest to the largest change with the three compilers:

.. list-table::
   :header-rows: 1
   :widths: 25 25 25 25

   * - Files
     - ``full``
     - ``ecs``
     - ``compressed``
   * - C
     - +48% to +54%
     - +33% to +42%
     - +55% to +72%
   * - C++
     - +25% to +27%
     - +19% to +24%
     - +32% to +40%
   * - Java
     - +49% to +55%
     - +36% to +43%
     - +55% to +72%
   * - JSON
     - +23% to +31%
     - +21% to +27%
     - +24% to +37%

The same on the Mac, with C and C++ headers of its SDK, Java sources of a JDK, and JSON
files of macOS and Apple's developer tools:

.. raw:: html
   :file: performance/long-tokens/mac-real-files.svg

.. list-table::
   :header-rows: 1
   :widths: 25 25 25 25

   * - Files
     - ``full``
     - ``ecs``
     - ``compressed``
   * - C
     - +75%
     - +53%
     - +62%
   * - C++
     - +31%
     - +22%
     - +26%
   * - Java
     - +76%
     - +54%
     - +58%
   * - JSON
     - +70%
     - +47%
     - +2%

No table was slower on these files. How much the option gains depends on the files too, so
compare the two computers with care. The JSON files of the Mac have much longer strings.

Short and long tokens
^^^^^^^^^^^^^^^^^^^^^

The same SQL lexer on two texts. *Long tokens* is SQL with long comments, strings and
names. *Ordinary text* is Python, Markdown and Java files, which the SQL lexer splits into
words, also inside comments.

How many times as fast the lexer is on long tokens:

.. raw:: html
   :file: performance/long-tokens/long.svg

The change of the speed on ordinary text:

.. raw:: html
   :file: performance/long-tokens/text.svg

Both as a table:

.. list-table::
   :header-rows: 1
   :widths: 36 16 16 16 16

   * -
     - clang
     - gcc
     - MSVC
     - Mac
   * - Long tokens, ``full``
     - 3.0 times
     - 3.1 times
     - 3.1 times
     - 3.9 times
   * - Long tokens, ``ecs``
     - 2.4 times
     - 2.5 times
     - 2.5 times
     - 2.8 times
   * - Long tokens, ``compressed``
     - 2.5 times
     - 3.0 times
     - 2.2 times
     - 2.3 times
   * - Ordinary text, ``full``
     - 0%
     - 0%
     - +2%
     - +7%
   * - Ordinary text, ``ecs``
     - +3%
     - +2%
     - +1%
     - +3%
   * - Ordinary text, ``compressed``
     - +5%
     - +6%
     - +6%
     - +4%

- On long tokens it helps everywhere.
- On ordinary text, no table is slower, and the change is at most 7%. With the large tables
  on the Intel computer it is at most 3%, which is hardly more than the noise of the
  measurement.

Measure your own
----------------

If the speed matters, try it with your compiler and your text. Generate the header with
``--long-tokens`` and with ``--no-long-tokens``, build your program with ``-O2`` or
``/O2``, and time both on the same large file, several times each. Compare the fastest
runs. Your actions take time too, so the change of the whole program is smaller than that
of the lexer.
