Command Line
============

.. code-block:: text

   cookcc-cpp [options] <grammar file> [compiler flags] [-- compiler flags]

For example:

.. code-block:: bash

   cookcc-cpp --cookcc-jar cookcc.jar calc.hpp -I include -std=c++20

The ``output`` option of the grammar class names the header to write, relative to
the grammar file. The first time, if the grammar file does not include the header yet,
the tool adds the ``#include`` after the last one in the file and says so. Move it if you
like. The tool never replaces a file that it did not write itself.

Options
-------

.. list-table::
   :header-rows: 1
   :widths: 35 65

   * - Option
     - Meaning
   * - ``-o <file>``
     - Write the header to this file instead, relative to the current directory.
       The class still needs its ``output`` option.
   * - ``--cookcc-jar <file>``
     - The CookCC jar. Without it, the environment variable ``COOKCC_JAR``.
   * - ``--lexer-table <format>``
     - ``full``, ``ecs`` or ``compressed``, instead of the option of the class.
   * - ``--parser-table <format>``
     - ``ecs`` or ``compressed``, instead of the option of the class.
   * - ``--long-tokens``, ``--no-long-tokens``
     - Make the lexer faster for long tokens, or not, instead of the option
       ``long_tokens`` of the class. See :doc:`/reference/long-tokens`.
   * - ``--keep-grammar``
     - Never change the grammar file. A missing ``#include`` is then an error. For
       builds.
   * - ``--dump-model``
     - Print the grammar as the tool read it, and stop.
   * - ``--dump-xcc``
     - Print the grammar as input for CookCC, and stop.
   * - ``--dump-xtx``
     - Run CookCC, print the tables, and stop.
   * - ``--version``
     - Print the versions of the tool and of libclang.
   * - ``--help``
     - Print a summary of the options.

Java comes from ``JAVA_HOME``, or else from the ``PATH``.

Compiler flags
--------------

The tool needs the flags that your compiler needs to read the grammar file. These
can follow the file name: ``-I``, ``-D``, ``-U``, ``-std=``, ``-isystem``, ``-iquote``
and ``-include``. Anything after ``--`` goes to Clang as it is. The default
standard is C++17.

``@<file>`` stands for the arguments in a file, one on each line.
