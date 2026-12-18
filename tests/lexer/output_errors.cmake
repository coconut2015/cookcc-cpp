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

# How cookcc-cpp treats the output file: a file it did not write, a header written for another
# base class name, and a grammar without a base class name.
#
#   cmake -DTOOL=<cookcc-cpp> -DJAR=<jar> -DTESTS=<tests dir> -DWORK=<dir> -P output_errors.cmake

file (REMOVE_RECURSE "${WORK}")
file (MAKE_DIRECTORY "${WORK}")
set (grammar "${TESTS}/lexer/trail/trail1.hpp")

function (run output expect_code expect_message)
    execute_process (
        COMMAND "${TOOL}" -o "${output}" --cookcc-jar "${JAR}" ${ARGN} "-I${WORK}"
        RESULT_VARIABLE code
        OUTPUT_VARIABLE out
        ERROR_VARIABLE err)
    if (NOT code EQUAL expect_code)
        message (FATAL_ERROR "exit code ${code}, not ${expect_code}:\n${out}${err}")
    endif ()
    if (NOT "${out}${err}" MATCHES "${expect_message}")
        message (FATAL_ERROR "no '${expect_message}' in:\n${out}${err}")
    endif ()
endfunction ()

# a file cookcc-cpp did not write stays as it is
set (mine "${WORK}/trail1_lexer.hpp")
file (WRITE "${mine}" "// my own file\n")
run ("${mine}" 1 "'[^']*trail1_lexer.hpp' exists and was not written by cookcc-cpp" "${grammar}")
file (READ "${mine}" text)
if (NOT text STREQUAL "// my own file\n")
    message (FATAL_ERROR "the file was replaced:\n${text}")
endif ()

# a header written for another name is replaced by a stub first, then by the real header
file (WRITE "${mine}" "// cookcc-cpp\n// cookcc-cpp base: OldName\n#error old\n")
run ("${mine}" 0 "^$" "${grammar}")
file (READ "${mine}" text)
if (NOT text MATCHES "\n// cookcc-cpp base: Trail1Lexer\n" OR NOT text MATCHES "yyLex")
    message (FATAL_ERROR "not the generated header:\n${text}")
endif ()

# writing code needs the base class name
run ("${WORK}/calculator.hpp" 1
     "calculator.hpp:6:[0-9]+: error: the generated base class needs a name: \\[\\[cookcc::option \\(base = CalcBase\\)\\]\\]"
     "${TESTS}/xtx/calculator.hpp")
if (EXISTS "${WORK}/calculator.hpp")
    message (FATAL_ERROR "a header was written without a base class name")
endif ()
