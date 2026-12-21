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

# One parser test: generates the parser of <DIR>/<NAME>.hpp with the TABLE format for the lexer
# and the parser, compiles it with driver.cpp, runs it on <DIR>/<INPUT>, and compares what it
# prints to stdout and stderr with <DIR>/<NAME>.output, the output of CookCC's Java parser.
#
#   cmake -DTOOL=<cookcc-cpp> -DJAR=<jar> -DCXX=<compiler> [-DCXXFLAGS=<flags>] -DDIR=<dir>
#         -DNAME=<name> -DCLASS=<class> -DINPUT=<input> -DTABLE=<table> -DWORK=<dir>
#         -P run_parser.cmake

file (REMOVE_RECURSE "${WORK}")
file (MAKE_DIRECTORY "${WORK}")

execute_process (
    COMMAND "${TOOL}" -o "${WORK}/${NAME}_parser.hpp" --lexer-table ${TABLE}
            --parser-table ${TABLE} --cookcc-jar "${JAR}" "${DIR}/${NAME}.hpp" "-I${WORK}"
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err)
if (NOT exit_code EQUAL 0)
    message (FATAL_ERROR "cookcc-cpp failed (${exit_code}):\n${out}${err}")
endif ()

separate_arguments (flags UNIX_COMMAND "${CXXFLAGS}")
if (MSVC)
    # cl and clang-cl
    list (PREPEND flags /nologo /std:c++17 /permissive- /EHsc /W4 /WX)
    set (exe "${WORK}/parser.exe")
    set (output "/Fo${WORK}/" "/Fe${exe}")
else ()
    list (PREPEND flags -std=c++17 -Wall -Wextra -Wshadow -Werror)
    set (exe "${WORK}/parser")
    set (output -o "${exe}")
endif ()
execute_process (
    COMMAND "${CXX}" ${flags} "-I${WORK}" "-I${DIR}"
            "-I${CMAKE_CURRENT_LIST_DIR}/../../include"
            "-DGRAMMAR_HEADER=\"${NAME}.hpp\"" -DGRAMMAR_CLASS=${CLASS}
            "${CMAKE_CURRENT_LIST_DIR}/driver.cpp" ${output}
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err)
if (NOT exit_code EQUAL 0)
    message (FATAL_ERROR "the generated parser does not compile:\n${out}${err}")
endif ()

# exit code 1 is a syntax error, which some tests are about
execute_process (
    COMMAND "${exe}" "${INPUT}"
    WORKING_DIRECTORY "${DIR}"
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE actual
    ERROR_VARIABLE actual)
if (NOT exit_code MATCHES "^[01]$")
    message (FATAL_ERROR "the parser failed (${exit_code}):\n${actual}")
endif ()

file (READ "${DIR}/${NAME}.output" expected)
if (MSVC)
    # stdout and stderr are text files on Windows
    string (REPLACE "\r" "" actual "${actual}")
    string (REPLACE "\r" "" expected "${expected}")
endif ()
if (NOT actual STREQUAL expected)
    file (WRITE "${WORK}/actual.output" "${actual}")
    message (FATAL_ERROR "the output differs from ${NAME}.output:\n${actual}")
endif ()
