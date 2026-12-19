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

# One case of using cookcc-cpp from CMake.
#
#   cmake -DSOURCE=<cookcc-cpp source> -DBUILD=<its build> -DCONFIG=<config> -DJAR=<jar>
#         -DGENERATOR=<generator> -DCXX=<compiler> -DWORK=<dir> -DCASE=<case> -P cmake.cmake
#
# example       installs the tool, builds examples/calculator with it, and changes its grammar
# library       cookcc_generate () for a library: its include directories, macros and standard
# operators     a grammar whose generated header needs cookcc/ast.hpp, from the installed tool
# makefiles     a Makefile generator: the header is generated again when it is deleted or when the
#               flags change
# duplicate     two targets with the same OUTPUT
# subdirectory  cookcc-cpp as a part of another project; it is only configured
# fetchcontent  a project that gets cookcc-cpp with FetchContent: builds the tool, then the
#               calculator with it

file (REMOVE_RECURSE "${WORK}")
file (MAKE_DIRECTORY "${WORK}")

function (run expect_message)
    execute_process (COMMAND ${ARGN} RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if (NOT code EQUAL 0)
        message (FATAL_ERROR "exit code ${code} from ${ARGN}:\n${out}${err}")
    endif ()
    string (REPLACE "\r" "" out "${out}${err}")
    if (NOT out MATCHES "${expect_message}")
        message (FATAL_ERROR "no '${expect_message}' in:\n${out}")
    endif ()
    set (output "${out}" PARENT_SCOPE)
endfunction ()

function (configure source)
    run ("" "${CMAKE_COMMAND}" -S "${source}" -B "${WORK}/build" -G "${GENERATOR}"
         "-DCMAKE_CXX_COMPILER=${CXX}" "-DCMAKE_PREFIX_PATH=${WORK}/install"
         "-DCOOKCC_JAR=${JAR}" -DCMAKE_BUILD_TYPE=Debug ${ARGN})
endfunction ()

if (NOT CASE MATCHES "^(subdirectory|fetchcontent)$")
    set (config)
    if (CONFIG)
        set (config --config "${CONFIG}")
    endif ()
    run ("" "${CMAKE_COMMAND}" --install "${BUILD}" ${config} --prefix "${WORK}/install")
endif ()
set (build "${CMAKE_COMMAND}" --build "${WORK}/build" --config Debug)

# runs the calculator of the example on the input
function (calc input expect)
    file (WRITE "${WORK}/input" "${input}")
    find_program (CALC calc PATHS "${WORK}/build" "${WORK}/build/Debug" NO_DEFAULT_PATH NO_CACHE)
    execute_process (COMMAND "${CALC}" INPUT_FILE "${WORK}/input"
                     RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE out)
    string (REPLACE "\r" "" out "${out}")
    if (NOT code EQUAL 0 OR NOT out STREQUAL expect)
        message (FATAL_ERROR "exit code ${code}, output:\n${out}")
    endif ()
endfunction ()

if (CASE STREQUAL "example")
    file (COPY "${SOURCE}/examples/calculator" DESTINATION "${WORK}")
    set (grammar "${WORK}/calculator/calc.hpp")
    file (READ "${grammar}" text)
    configure ("${WORK}/calculator")
    run ("Generating calc_parser.hpp from calc.hpp" ${build})
    if (output MATCHES "warning")
        message (FATAL_ERROR "warnings:\n${output}")
    endif ()
    calc ("1 + 2 * 3\n(4 - 1) / 3\n" "7\n1\n")
    calc ("+\n" "syntax error: unexpected ADD, expecting '\\n', '(', a number or end of input\n")

    # nothing to do
    run ("" ${build})
    if (output MATCHES "Generating")
        message (FATAL_ERROR "generated again:\n${output}")
    endif ()

    # the grammar changes; on some file systems time stamps have whole seconds
    execute_process (COMMAND "${CMAKE_COMMAND}" -E sleep 1.1)
    string (REPLACE "ADD [[cookcc::left]]" "ADD [[cookcc::left, cookcc::token_name (\"plus\")]]"
            changed "${text}")
    file (WRITE "${grammar}" "${changed}")
    run ("Generating" ${build})
    calc ("+\n" "syntax error: unexpected plus, expecting '\\n', '(', a number or end of input\n")

    # a build does not add the #include
    execute_process (COMMAND "${CMAKE_COMMAND}" -E sleep 1.1)
    string (REPLACE "#include \"calc_parser.hpp\"\n" "" changed "${text}")
    file (WRITE "${grammar}" "${changed}")
    execute_process (COMMAND ${build} RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE out)
    if (code EQUAL 0 OR NOT out MATCHES "error: the grammar does not include its output")
        message (FATAL_ERROR "exit code ${code}:\n${out}")
    endif ()

elseif (CASE STREQUAL "library")
    configure ("${SOURCE}/tests/cmake/library")
    run ("" ${build})
    find_program (APP app PATHS "${WORK}/build" "${WORK}/build/Debug" NO_DEFAULT_PATH NO_CACHE)
    run ("^3 words\n$" "${APP}")

elseif (CASE STREQUAL "operators")
    file (COPY "${SOURCE}/tests/docs/lists.hpp" DESTINATION "${WORK}")
    file (WRITE "${WORK}/main.cpp" "#include \"lists.hpp\"
int main ()
{
    Lists lists;
    lists.setInput (\"a: 1 2 3;\");
    return lists.yyParse ();
}
")
    file (WRITE "${WORK}/CMakeLists.txt" "cmake_minimum_required (VERSION 3.20)
project (operators LANGUAGES CXX)
set (CMAKE_CXX_STANDARD 17)
find_package (cookcc-cpp REQUIRED)
add_executable (app main.cpp)
cookcc_generate (TARGET app GRAMMAR lists.hpp OUTPUT lists_parser.hpp)
")
    configure ("${WORK}")
    run ("" ${build})
    find_program (APP app PATHS "${WORK}/build" "${WORK}/build/Debug" NO_DEFAULT_PATH NO_CACHE)
    run ("^a: 6\n$" "${APP}")

elseif (CASE STREQUAL "makefiles")
    if (GENERATOR MATCHES "Makefiles")
    elseif (CMAKE_HOST_WIN32)
        set (GENERATOR "NMake Makefiles")
    else ()
        set (GENERATOR "Unix Makefiles")
    endif ()
    file (COPY "${SOURCE}/examples/calculator" DESTINATION "${WORK}")
    configure ("${WORK}/calculator")
    run ("Generating calc_parser.hpp from calc.hpp" ${build})
    run ("" ${build})
    if (output MATCHES "Generating")
        message (FATAL_ERROR "generated again:\n${output}")
    endif ()

    file (REMOVE "${WORK}/build/calc_parser.hpp")
    run ("Generating calc_parser.hpp from calc.hpp" ${build})
    calc ("1 + 2 * 3\n" "7\n")
    run ("" ${build})
    if (output MATCHES "Generating")
        message (FATAL_ERROR "generated again after it was deleted:\n${output}")
    endif ()

    execute_process (COMMAND "${CMAKE_COMMAND}" -E sleep 1.1)
    file (APPEND "${WORK}/calculator/CMakeLists.txt"
          "target_compile_definitions (calc PRIVATE EXTRA)\n")
    run ("Generating calc_parser.hpp from calc.hpp" ${build})
    calc ("1 + 2 * 3\n" "7\n")

elseif (CASE STREQUAL "duplicate")
    set (calculator "${SOURCE}/examples/calculator")
    file (WRITE "${WORK}/CMakeLists.txt" "cmake_minimum_required (VERSION 3.20)
project (duplicate LANGUAGES CXX)
find_package (cookcc-cpp REQUIRED)
foreach (name calc calc_test)
    add_executable (\${name} \"${calculator}/main.cpp\")
    cookcc_generate (TARGET \${name} GRAMMAR \"${calculator}/calc.hpp\" OUTPUT calc_parser.hpp)
endforeach ()
")
    execute_process (COMMAND "${CMAKE_COMMAND}" -S "${WORK}" -B "${WORK}/build" -G "${GENERATOR}"
                             "-DCMAKE_CXX_COMPILER=${CXX}" "-DCMAKE_PREFIX_PATH=${WORK}/install"
                             "-DCOOKCC_JAR=${JAR}"
                     RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE out)
    string (REGEX REPLACE "[ \r\n]+" " " out "${out}")
    if (code EQUAL 0 OR NOT out MATCHES "calc_parser.hpp' is already generated for the target 'calc'"
        OR NOT out MATCHES "put it in a library" OR out MATCHES "custom rule")
        message (FATAL_ERROR "exit code ${code}:\n${out}")
    endif ()

elseif (CASE STREQUAL "subdirectory")
    file (WRITE "${WORK}/CMakeLists.txt" "cmake_minimum_required (VERSION 3.20)
project (outer LANGUAGES CXX)
add_subdirectory (\"${SOURCE}\" cookcc-cpp)
add_executable (calc \"${SOURCE}/examples/calculator/main.cpp\")
cookcc_generate (TARGET calc GRAMMAR \"${SOURCE}/examples/calculator/calc.hpp\"
                 OUTPUT calc_parser.hpp)
if (TARGET unit_tests)
    message (FATAL_ERROR \"the tests of cookcc-cpp are in the build\")
endif ()
")
    configure ("${WORK}" "-DLIBCLANG_ROOT=${LIBCLANG_ROOT}")

elseif (CASE STREQUAL "fetchcontent")
    file (COPY "${SOURCE}/examples/calculator/calc.hpp" "${SOURCE}/examples/calculator/main.cpp"
          DESTINATION "${WORK}")
    file (WRITE "${WORK}/CMakeLists.txt" "cmake_minimum_required (VERSION 3.20)
project (outer LANGUAGES CXX)
set (CMAKE_CXX_STANDARD 17)
include (FetchContent)
FetchContent_Declare (cookcc-cpp
    GIT_REPOSITORY https://github.com/coconut2015/cookcc-cpp
    GIT_TAG master)
FetchContent_MakeAvailable (cookcc-cpp)
add_executable (calc main.cpp)
cookcc_generate (TARGET calc GRAMMAR calc.hpp OUTPUT calc_parser.hpp)
")
    # this source instead of a download
    configure ("${WORK}" "-DLIBCLANG_ROOT=${LIBCLANG_ROOT}"
               "-DFETCHCONTENT_SOURCE_DIR_COOKCC-CPP=${SOURCE}")
    run ("Generating calc_parser.hpp from calc.hpp" ${build})
    calc ("1 + 2 * 3\n" "7\n")

    # nothing to do
    run ("" ${build})
    if (output MATCHES "Generating")
        message (FATAL_ERROR "generated again:\n${output}")
    endif ()

else ()
    message (FATAL_ERROR "unknown case '${CASE}'")
endif ()
