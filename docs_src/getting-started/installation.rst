Installation
============

Requirements
------------

To build the tool:

- CMake 3.20 or later
- A C++17 compiler
- libclang 22 with its headers

To generate code:

- Java 8 or later
- A CookCC jar, version 1.0.0 or later

To compile the generated header:

- A C++17 compiler: GCC, Clang, Apple Clang, MSVC or clang-cl. The automatic tests run
  with all of them but Apple Clang.
- The header ``cookcc/ast.hpp``, which is installed with the tool, if the grammar has
  :ref:`lists or groups <values-operators>`.

Getting libclang
----------------

Debian and Ubuntu
   Install ``libclang-22-dev`` from `apt.llvm.org <https://apt.llvm.org>`__.
   The build finds it in ``/usr/lib/llvm-22``.

macOS
   Run ``brew install llvm@22``, and configure with
   ``-DLIBCLANG_ROOT="$(brew --prefix llvm@22)"``.

Windows
   Install LLVM 22 from the `LLVM releases
   <https://github.com/llvm/llvm-project/releases>`__, and configure with
   ``-DLIBCLANG_ROOT=<the LLVM directory>``. Build in a Visual Studio
   developer prompt.

Building the tool
-----------------

.. code-block:: bash

   git clone https://github.com/coconut2015/cookcc-cpp
   cd cookcc-cpp
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release
   cmake --install build --config Release --prefix <where to install>

Check that it runs:

.. code-block:: bash

   <where to install>/bin/cookcc-cpp --version

The installed tool looks for libclang where it was during the build, except on
Windows, where ``libclang.dll`` is installed next to the tool.

Getting the CookCC jar
----------------------

cookcc-cpp needs CookCC's ``-lang xtx`` output, which no CookCC release has yet.
Until 1.0.0 is released, build the jar from CookCC's master branch. This needs
JDK 8 or later and Maven:

.. code-block:: bash

   git clone https://github.com/coconut2015/cookcc
   cd cookcc
   bash make.sh package --skip-tests

The jar is ``dist/cookcc-1.0.0-SNAPSHOT.jar``. On Windows, use ``make.cmd``.
A jar built before 26 December 2026 is too old for compressed parser tables, and the
tool says so: build it again.
See CookCC's :cookcc:`build instructions <reference/building>`.

Put the path of the jar in the environment variable ``COOKCC_JAR``, and both the
tool and CMake find it.

Next steps
----------

Continue with the :doc:`quick-start`, which builds a small calculator.
