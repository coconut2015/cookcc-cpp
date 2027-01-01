# Copyright (c) 2026, Heng Yuan
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# One lexer test: generates the lexer of <DIR>/<NAME>.hpp with the TABLE format, compiles it with
# driver.cpp, runs it on <DIR>/<INPUT> in DIR, and compares what it prints with <DIR>/<NAME>.output,
# the output of CookCC's Java lexer for the same grammar.
#
#   cmake -DTOOL=<cookcc-cpp> -DJAR=<jar> -DCXX=<compiler> [-DCXXFLAGS=<flags>] -DDIR=<dir>
#         -DNAME=<name> -DCLASS=<class> -DINPUT=<input> -DTABLE=<table> -DWORK=<dir>
#         [-DARGS=<buffer size> [mem]] [-DCONTAINS=<text>] [-DLACKS=<text>] [-DTOOLFLAGS=<flags>]
#         -P run_lexer.cmake
#
# ARGS go to driver.cpp after the input: a buffer size, and "mem" to read from memory.
# CONTAINS is text that the generated header must have, and LACKS text that it must not have.
# TOOLFLAGS go to cookcc-cpp.

separate_arguments (tool_flags UNIX_COMMAND "${TOOLFLAGS}")
file (REMOVE_RECURSE "${WORK}")
file (MAKE_DIRECTORY "${WORK}")

execute_process (
    COMMAND "${TOOL}" -o "${WORK}/${NAME}_lexer.hpp" --lexer-table ${TABLE} --cookcc-jar "${JAR}"
            ${tool_flags} "${DIR}/${NAME}.hpp" "-I${WORK}"
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err)
if (NOT exit_code EQUAL 0)
    message (FATAL_ERROR "cookcc-cpp failed (${exit_code}):\n${out}${err}")
endif ()
file (READ "${WORK}/${NAME}_lexer.hpp" header)
if (CONTAINS)
    string (FIND "${header}" "${CONTAINS}" found)
    if (found EQUAL -1)
        message (FATAL_ERROR "the generated header has no '${CONTAINS}'")
    endif ()
endif ()
if (LACKS)
    string (FIND "${header}" "${LACKS}" found)
    if (NOT found EQUAL -1)
        message (FATAL_ERROR "the generated header has '${LACKS}'")
    endif ()
endif ()

# The tags are unknown attributes to the compiler; DESIGN.md section 6. Everything else, the
# generated code included, compiles with -Wall -Wextra -Wshadow -Werror. -Wshadow is about names in
# the generated code that hide a lexer state, as /W4 of MSVC is.
separate_arguments (flags UNIX_COMMAND "${CXXFLAGS}")
if (MSVC)
    # cl and clang-cl; some grammars have characters outside ASCII
    list (PREPEND flags /utf-8 /nologo /std:c++17 /permissive- /EHsc /W4 /WX)
    set (exe "${WORK}/lexer.exe")
    set (output "/Fo${WORK}/" "/Fe${exe}")
else ()
    list (PREPEND flags -std=c++17 -Wall -Wextra -Wshadow -Werror)
    set (exe "${WORK}/lexer")
    set (output -o "${exe}")
endif ()
separate_arguments (run_args UNIX_COMMAND "${ARGS}")
execute_process (
    COMMAND "${CXX}" ${flags} "-I${WORK}" "-I${DIR}"
            "-DGRAMMAR_HEADER=\"${NAME}.hpp\"" -DGRAMMAR_CLASS=${CLASS}
            "${CMAKE_CURRENT_LIST_DIR}/driver.cpp" ${output}
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err)
if (NOT exit_code EQUAL 0)
    message (FATAL_ERROR "the generated lexer does not compile:\n${out}${err}")
endif ()

execute_process (
    COMMAND "${exe}" "${INPUT}" ${run_args}
    WORKING_DIRECTORY "${DIR}"
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE actual
    ERROR_VARIABLE err)
if (NOT exit_code EQUAL 0)
    message (FATAL_ERROR "the lexer failed (${exit_code}):\n${actual}${err}")
endif ()

file (READ "${DIR}/${NAME}.output" expected)
if (MSVC)
    # stdout and stderr are text files on Windows
    string (REPLACE "\r" "" actual "${actual}")
    string (REPLACE "\r" "" expected "${expected}")
endif ()
if (NOT actual STREQUAL expected)
    file (WRITE "${WORK}/actual.output" "${actual}")
    message (FATAL_ERROR "output differs from ${NAME}.output; see ${WORK}/actual.output\n"
                         "=== expected\n${expected}=== actual\n${actual}")
endif ()
