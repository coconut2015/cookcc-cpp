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

# One golden test: runs cookcc-cpp --dump-<MODE> on a grammar header and compares the exit code,
# the output and the messages with <name>.expected.
#
#   cmake -DTOOL=<cookcc-cpp> -DDIR=<dir> -DNAME=<name> [-DMODE=model|xcc|xtx] [-DJAR=<jar>]
#         -P run_golden.cmake
#
# MODE defaults to model. With MODE=header, the tool writes the generated header to the directory
# WORK, for errors that only show then. JAR, the CookCC jar, is passed as COOKCC_JAR. A first line
# "// args: ..." in the header gives extra command line arguments; a later --dump-* option there
# wins over MODE. With
# -DUPDATE=ON (or COOKCC_UPDATE_GOLDEN=1 in the environment), the .expected file is rewritten
# instead; review the change before committing it.

if (NOT MODE)
    set (MODE model)
endif ()
if (JAR)
    set (ENV{COOKCC_JAR} "${JAR}")
endif ()
set (header "${NAME}.hpp")
set (expected_file "${DIR}/${NAME}.expected")

file (STRINGS "${DIR}/${header}" first_line LIMIT_COUNT 1)
set (extra_args)
if (first_line MATCHES "^// args: (.*)$")
    separate_arguments (extra_args UNIX_COMMAND "${CMAKE_MATCH_1}")
endif ()

if (MODE STREQUAL "header")
    file (MAKE_DIRECTORY "${WORK}")
    set (mode_args -o "${WORK}/${NAME}_parser.hpp" "-I${WORK}")
else ()
    set (mode_args --dump-${MODE})
endif ()

execute_process (
    COMMAND "${TOOL}" ${mode_args} ${header} ${extra_args}
    WORKING_DIRECTORY "${DIR}"
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err)

set (actual "exit ${exit_code}\n--- stdout\n${out}--- stderr\n${err}")

if (UPDATE OR "$ENV{COOKCC_UPDATE_GOLDEN}")
    file (WRITE "${expected_file}" "${actual}")
    message (STATUS "updated ${expected_file}")
    return ()
endif ()

if (NOT EXISTS "${expected_file}")
    message (FATAL_ERROR "missing ${expected_file}; actual output:\n${actual}")
endif ()
file (READ "${expected_file}" expected)
if (NOT actual STREQUAL expected)
    message (FATAL_ERROR "output differs from ${NAME}.expected\n"
                        "=== expected\n${expected}=== actual\n${actual}")
endif ()
