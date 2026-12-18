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

# A CookCC from before XTX: JAVA_HOME points to a "java" that prints what CookCC 0.4 prints for
# -lang xtx and exits with 1. The tool must say that the jar is too old.
#
#   cmake -DTOOL=<cookcc-cpp> -DDIR=<tests/xtx> -DJAR=<jar> -DWORK=<dir> -P old_cookcc.cmake

file (REMOVE_RECURSE "${WORK}")
file (WRITE "${WORK}/bin/java"
      "#!/bin/sh\n"
      "echo 'error: unknown output language: xtx'\n"
      "echo 'java.lang.IllegalArgumentException: unknown output language: xtx'\n"
      "echo '	at org.yuanheng.cookcc.Main.getCodeGen(Main.java:440)'\n"
      "exit 1\n")
file (CHMOD "${WORK}/bin/java" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)

set (ENV{JAVA_HOME} "${WORK}")
execute_process (
    COMMAND "${TOOL}" --dump-xtx --cookcc-jar "${JAR}" calculator.hpp
    WORKING_DIRECTORY "${DIR}"
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err)

set (expected "cookcc-cpp: error: the CookCC jar '${JAR}' cannot write XTX (-lang xtx); cookcc-cpp needs CookCC 1.0.0 or newer\n")
if (NOT exit_code EQUAL 1 OR NOT out STREQUAL "" OR NOT err STREQUAL expected)
    message (FATAL_ERROR "exit ${exit_code}\n--- stdout\n${out}--- stderr\n${err}"
                        "--- expected stderr\n${expected}")
endif ()
