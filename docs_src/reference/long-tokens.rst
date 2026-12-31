The Option long_tokens
======================

The option ``long_tokens`` makes the lexer faster for long tokens, such as comments,
strings and long names. The lexer finds the same tokens. It is on by default, as most
lexers gain from it. Tokens of a few characters can take longer, though, and this page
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
     - 7 to 70% faster on C, C++ and Java files
   * - Reads data with many strings, such as JSON
     - Yes
     - 7 to 41% faster with ``ecs`` and ``compressed``, and 8% slower to 61% faster with
       ``full``
   * - Reads mostly long text, such as large comments or strings
     - Yes
     - 2.4 to 4 times as fast, with a token every 49 characters
   * - Splits all of its text into words and signs
     - Measure it
     - 17% slower to 6% faster, with a token every 2.7 characters
   * - Takes only a small part of the run time of your program
     - Either way
     - The difference will hardly show

What counts is how much of the *text* is in long tokens, not how many tokens are long. In
the C files, only 17% of the tokens have 8 characters or more, but 80% of the text is in
them.

How long is long?
-----------------

The option pays off from about 8 characters, and at about 32 the lexer is twice as fast.
Tokens of 4 characters are slower. This is the change of the speed for texts of names or
strings, each followed by a space, on an Intel computer. Each range is from the smallest
to the largest change with clang, gcc and MSVC. Blue is faster, and red slower:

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
     - -17% to -2%
     - -7% to -1%
     - -14% to 0%
   * - 6
     - -11% to +11%
     - -6% to +19%
     - -1% to +12%
   * - 8
     - +4% to +22%
     - +10% to +31%
     - +19% to +32%
   * - 12
     - +24% to +41%
     - +26% to +44%
     - +43% to +63%
   * - 16
     - +43% to +58%
     - +42% to +60%
     - +61% to +82%
   * - 24
     - +79% to +96%
     - +79% to +90%
     - +88% to +132%
   * - 32
     - +114% to +133%
     - +97% to +108%
     - +109% to +158%
   * - 64
     - +206% to +218%
     - +162% to +173%
     - +153% to +205%

The lengths are averages, and varied by up to a quarter.

What it costs
-------------

- **Speed on short tokens.** This is the only real disadvantage. On the text that was split
  into words, ``ecs`` was up to 17% slower, ``full`` up to 14%, and ``compressed`` at most
  3%. If all tokens have about 4 characters, ``compressed`` can be up to 14% slower too.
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
but has nothing to skip, so such tokens are slower.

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
was then 17%, with ``ecs`` on the Mac.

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
     - +33% to +43%
     - +34% to +37%
     - +53% to +64%
   * - C++
     - +13% to +24%
     - +17% to +21%
     - +27% to +37%
   * - Java
     - +38% to +47%
     - +38% to +41%
     - +59% to +63%
   * - JSON
     - -8% to +32%
     - +17% to +29%
     - +28% to +35%

The same on the Mac, with C and C++ headers of its SDK, Java sources of a JDK, and JSON
files of macOS:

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
     - +50%
     - +33%
     - +70%
   * - C++
     - +13%
     - +7%
     - +26%
   * - Java
     - +55%
     - +35%
     - +70%
   * - JSON
     - +61%
     - +41%
     - +7%

Only ``full`` with clang on the Intel computer was slower, on JSON. How much the option
gains depends on the files too, so compare the two computers with care.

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
     - 3.6 times
     - 3.4 times
     - 3.6 times
     - 4.0 times
   * - Long tokens, ``ecs``
     - 3.1 times
     - 2.8 times
     - 3.0 times
     - 3.0 times
   * - Long tokens, ``compressed``
     - 2.7 times
     - 2.8 times
     - 2.5 times
     - 2.4 times
   * - Ordinary text, ``full``
     - -14%
     - -3%
     - +2%
     - -11%
   * - Ordinary text, ``ecs``
     - +2%
     - -1%
     - +2%
     - -15%
   * - Ordinary text, ``compressed``
     - -2%
     - 0%
     - +6%
     - -3%

- On long tokens it helps everywhere.
- On ordinary text, the effect depends on the compiler, the computer and the table. The
  large tables are clearly slower on the Mac, and so is ``full`` with clang on the Intel
  computer. With gcc the change is at most about 3%, which is hardly more than the noise
  of the measurement. With MSVC no table is slower.

Measure your own
----------------

If the speed matters, try it with your compiler and your text. Generate the header with
``--long-tokens`` and with ``--no-long-tokens``, build your program with ``-O2`` or
``/O2``, and time both on the same large file, several times each. Compare the fastest
runs. Your actions take time too, so the change of the whole program is smaller than that
of the lexer.
