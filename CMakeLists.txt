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

cmake_minimum_required (VERSION 3.20)

project (cookcc-cpp VERSION 0.0.1 LANGUAGES CXX)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)

option (COOKCC_WERROR "Treat compiler warnings as errors" OFF)
option (COOKCC_COVERAGE "Build the tool's code with --coverage (gcc or clang), for gcovr" OFF)

# libclang: the C API header and library. LIBCLANG_ROOT points at an LLVM install, such as
# /usr/lib/llvm-22; without it, LLVM 22 in its Debian/Ubuntu place is tried, then the default paths.
set (LIBCLANG_ROOT "" CACHE PATH "LLVM install directory that holds include/clang-c and lib/libclang")
set (_libclang_hints)
if (LIBCLANG_ROOT)
    list (APPEND _libclang_hints "${LIBCLANG_ROOT}")
endif ()
list (APPEND _libclang_hints /usr/lib/llvm-22)

find_path (LIBCLANG_INCLUDE_DIR clang-c/Index.h HINTS ${_libclang_hints} PATH_SUFFIXES include)
find_library (LIBCLANG_LIBRARY NAMES clang libclang HINTS ${_libclang_hints} PATH_SUFFIXES lib)
if (NOT LIBCLANG_INCLUDE_DIR OR NOT LIBCLANG_LIBRARY)
    message (FATAL_ERROR "libclang not found: set LIBCLANG_ROOT to an LLVM 22 install "
                         "(for example -DLIBCLANG_ROOT=/usr/lib/llvm-22)")
endif ()
message (STATUS "libclang: ${LIBCLANG_LIBRARY}")

# the compiler's own headers, such as stdarg.h; the libclang of Homebrew does not find them
get_filename_component (_libclang_dir "${LIBCLANG_LIBRARY}" DIRECTORY)
file (GLOB _clang_headers "${_libclang_dir}/clang/*/include/stdarg.h")
set (CLANG_RESOURCE_DIR "")
if (_clang_headers)
    list (GET _clang_headers 0 _clang_header)
    get_filename_component (CLANG_RESOURCE_DIR "${_clang_header}/../.." ABSOLUTE)
endif ()
message (STATUS "clang headers: ${CLANG_RESOURCE_DIR}")

add_library (libclang UNKNOWN IMPORTED)
set_target_properties (libclang PROPERTIES
    IMPORTED_LOCATION "${LIBCLANG_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${LIBCLANG_INCLUDE_DIR}")

# warnings for the tool's own code
add_library (cookcc_warnings INTERFACE)
if (MSVC)
    # getenv and strerror
    target_compile_definitions (cookcc_warnings INTERFACE _CRT_SECURE_NO_WARNINGS)
    target_compile_options (cookcc_warnings INTERFACE /W4 $<$<BOOL:${COOKCC_WERROR}>:/WX>)
else ()
    target_compile_options (cookcc_warnings INTERFACE -Wall -Wextra -Wpedantic
                            $<$<BOOL:${COOKCC_WERROR}>:-Werror>)
endif ()

configure_file (src/version.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/version.hpp" @ONLY)

# the templates of the generated code, as string literals
file (GLOB _templates CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/codegen/templates/*.inja")
string (REPLACE ";" "|" _template_list "${_templates}")
add_custom_command (
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/codegen/templates_data.hpp"
    COMMAND "${CMAKE_COMMAND}"
            "-DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/generated/codegen/templates_data.hpp"
            "-DTEMPLATES=${_template_list}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/src/codegen/templates.cmake"
    DEPENDS ${_templates} src/codegen/templates.cmake
    COMMENT "Embedding the templates of the generated code"
    VERBATIM)

# everything but main (), so that the tests can link it
add_library (cookcc_core STATIC
    src/codegen/header.cpp
    src/codegen/templates.cpp
    src/codegen/value_types.cpp
    src/cookcc/mapping.cpp
    src/cookcc/runner.cpp
    src/cookcc/xml.cpp
    src/cookcc/xtx.cpp
    src/model/diagnostics.cpp
    src/model/grammar.cpp
    src/model/utf8.cpp
    src/output/include.cpp
    src/reader/libclang.cpp
    src/reader/reader.cpp
    src/tags/args.cpp
    src/tags/string_literal.cpp
    src/tags/tag_parser.cpp
    src/xcc/writer.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/generated/codegen/templates_data.hpp")
target_include_directories (cookcc_core PUBLIC src "${CMAKE_CURRENT_BINARY_DIR}/generated")
# inja and nlohmann/json, for the templates only
target_include_directories (cookcc_core SYSTEM PRIVATE third_party)
target_link_libraries (cookcc_core PUBLIC libclang PRIVATE cookcc_warnings)
if (COOKCC_COVERAGE)
    # the library holds all of the tool's code but main (); the tests and the tool link it
    target_compile_options (cookcc_core PRIVATE --coverage -O0)
    target_link_options (cookcc_core INTERFACE --coverage)
endif ()

add_executable (cookcc-cpp src/main.cpp)
target_link_libraries (cookcc-cpp PRIVATE cookcc_core cookcc_warnings)
if (COOKCC_COVERAGE)
    target_compile_options (cookcc-cpp PRIVATE --coverage -O0)
endif ()

if (WIN32)
    # libclang.dll has to be next to the tool
    find_file (LIBCLANG_DLL libclang.dll HINTS ${_libclang_hints} PATH_SUFFIXES bin)
    if (LIBCLANG_DLL)
        add_custom_command (TARGET cookcc-cpp POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${LIBCLANG_DLL}"
                    "$<TARGET_FILE_DIR:cookcc-cpp>")
        install (FILES "${LIBCLANG_DLL}" DESTINATION bin)
    endif ()
endif ()

# find_package (cookcc-cpp) after an install; the same function with add_subdirectory () and
# FetchContent
include (cmake/CookCC.cmake)
include (CMakePackageConfigHelpers)
# the tool finds libclang where it was when it was built
set_target_properties (cookcc-cpp PROPERTIES INSTALL_RPATH_USE_LINK_PATH ON)
install (TARGETS cookcc-cpp EXPORT cookcc-cpp RUNTIME DESTINATION bin)
install (EXPORT cookcc-cpp NAMESPACE cookcc:: FILE cookcc-cppTargets.cmake
         DESTINATION lib/cmake/cookcc-cpp)
# what the generated headers include for the operators of the extended grammar
install (FILES include/cookcc/ast.hpp DESTINATION include/cookcc)
write_basic_package_version_file ("${CMAKE_CURRENT_BINARY_DIR}/cookcc-cppConfigVersion.cmake"
                                  COMPATIBILITY SameMinorVersion)
install (FILES cmake/cookcc-cppConfig.cmake cmake/CookCC.cmake
               "${CMAKE_CURRENT_BINARY_DIR}/cookcc-cppConfigVersion.cmake"
         DESTINATION lib/cmake/cookcc-cpp)

# the tests are for this project, not for one that has it as a part
if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    include (CTest)
    if (BUILD_TESTING)
        add_subdirectory (tests)
    endif ()
endif ()
