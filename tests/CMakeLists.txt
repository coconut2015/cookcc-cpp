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

add_library (doctest INTERFACE)
target_include_directories (doctest SYSTEM INTERFACE "${PROJECT_SOURCE_DIR}/third_party/doctest")

# unit tests (doctest), all in one executable
add_executable (unit_tests
    unit/main.cpp
    unit/libclang_test.cpp
    unit/tags_test.cpp
    unit/xtx_test.cpp)
target_link_libraries (unit_tests PRIVATE cookcc_core doctest cookcc_warnings)
add_test (NAME unit COMMAND unit_tests)

# golden tests: each <dir>/<name>.hpp against <dir>/<name>.expected
function (add_golden_tests dir mode)
    file (GLOB headers CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${dir}/*.hpp")
    foreach (header ${headers})
        get_filename_component (name "${header}" NAME_WE)
        add_test (NAME ${dir}.${name}
                  COMMAND "${CMAKE_COMMAND}" -DTOOL=$<TARGET_FILE:cookcc-cpp>
                          -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/${dir} -DNAME=${name} -DMODE=${mode}
                          -DJAR=${COOKCC_JAR} -P ${CMAKE_CURRENT_SOURCE_DIR}/run_golden.cmake)
    endforeach ()
endfunction ()

# C++ grammar to model, and the reader's errors
add_golden_tests (grammar model)

# through CookCC: .xcc out, XTX in, and CookCC's messages at the C++ tags; needs the jar
set (COOKCC_JAR "$ENV{COOKCC_JAR}" CACHE FILEPATH "The CookCC jar (1.0.0 or newer) for the tests")
if (COOKCC_JAR)
    add_golden_tests (xtx xtx)

    # a CookCC from before XTX, played by a java that answers as it does
    add_test (NAME xtx.old_cookcc
              COMMAND "${CMAKE_COMMAND}" -DTOOL=$<TARGET_FILE:cookcc-cpp>
                      -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/xtx -DJAR=${COOKCC_JAR}
                      -DWORK=${CMAKE_CURRENT_BINARY_DIR}/old_cookcc
                      -P ${CMAKE_CURRENT_SOURCE_DIR}/xtx/old_cookcc.cmake)
else ()
    message (WARNING "COOKCC_JAR is not set: the tests that run CookCC are left out")
endif ()

# the command line
add_test (NAME cli.version COMMAND cookcc-cpp --version)
set_tests_properties (cli.version PROPERTIES
    PASS_REGULAR_EXPRESSION "^cookcc-cpp ${PROJECT_VERSION}\nlibclang: [^\n]*clang version 22\\.")

add_test (NAME cli.help COMMAND cookcc-cpp --help)
set_tests_properties (cli.help PROPERTIES PASS_REGULAR_EXPRESSION "^Usage: cookcc-cpp ")

# bad input must fail
add_test (NAME cli.no_args COMMAND cookcc-cpp)
set_tests_properties (cli.no_args PROPERTIES WILL_FAIL ON)

add_test (NAME cli.unknown_option COMMAND cookcc-cpp --no-such-option)
set_tests_properties (cli.unknown_option PROPERTIES WILL_FAIL ON)

add_test (NAME cli.unknown_option_message COMMAND cookcc-cpp --no-such-option)
set_tests_properties (cli.unknown_option_message PROPERTIES
    PASS_REGULAR_EXPRESSION "unknown option '--no-such-option'")
