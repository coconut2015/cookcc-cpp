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

# One golden test: runs cookcc-cpp --dump-model on a grammar header and compares the exit code,
# the model and the messages with <name>.expected.
#
#   cmake -DTOOL=<cookcc-cpp> -DDIR=<tests/grammar> -DNAME=<name> -P run_golden.cmake
#
# A first line "// args: ..." in the header gives extra command line arguments. With
# -DUPDATE=ON (or COOKCC_UPDATE_GOLDEN=1 in the environment), the .expected file is rewritten
# instead; review the change before committing it.

set (header "${NAME}.hpp")
set (expected_file "${DIR}/${NAME}.expected")

file (STRINGS "${DIR}/${header}" first_line LIMIT_COUNT 1)
set (extra_args)
if (first_line MATCHES "^// args: (.*)$")
    separate_arguments (extra_args UNIX_COMMAND "${CMAKE_MATCH_1}")
endif ()

execute_process (
    COMMAND "${TOOL}" --dump-model ${header} ${extra_args}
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
