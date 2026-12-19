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

#[=[
Generates the lexer and parser of a grammar class in the build of a target:

    cookcc_generate (TARGET <target>
                     GRAMMAR <file>
                     OUTPUT <file>
                     [SOURCES <file>...]
                     [DEPENDS <file>...]
                     [LEXER_TABLE full|ecs|compressed]
                     [PARSER_TABLE ecs|compressed]
                     [FLAGS <flag>...])

TARGET    an executable or a library. The header is generated before it is compiled, and its
          include directories and macros are used to read the grammar.
GRAMMAR   the file with the grammar class. It has to #include the output itself: the build never
          changes it. It is generated again when this file changes.
OUTPUT    the header to generate, relative to CMAKE_CURRENT_BINARY_DIR. Its directory is added to
          the include directories of the target. It wins over the output option of the class.
SOURCES   the sources that include the grammar. The compiler flag that turns off the warnings about
          the [[cookcc::...]] tags is added to these only; without SOURCES, to the whole target.
DEPENDS   other files that change the grammar, such as headers with macros it uses.
FLAGS     more flags for reading the grammar, such as -std=c++20. The standard is the CXX_STANDARD
          of the target, or C++17.

The CookCC jar is the cache variable COOKCC_JAR, which starts as the environment variable.
]=]

file (TO_CMAKE_PATH "$ENV{COOKCC_JAR}" _cookcc_jar)
set (COOKCC_JAR "${_cookcc_jar}" CACHE FILEPATH "The CookCC jar (1.0.0 or newer)")

function (cookcc_generate)
    cmake_parse_arguments (PARSE_ARGV 0 arg "" "TARGET;GRAMMAR;OUTPUT;LEXER_TABLE;PARSER_TABLE"
                           "SOURCES;DEPENDS;FLAGS")
    if (DEFINED arg_UNPARSED_ARGUMENTS)
        message (FATAL_ERROR "cookcc_generate: unknown arguments: ${arg_UNPARSED_ARGUMENTS}")
    endif ()
    foreach (name TARGET GRAMMAR OUTPUT)
        if (NOT arg_${name})
            message (FATAL_ERROR "cookcc_generate: ${name} is missing")
        endif ()
    endforeach ()
    if (NOT TARGET "${arg_TARGET}")
        message (FATAL_ERROR "cookcc_generate: there is no target '${arg_TARGET}'")
    endif ()
    if (NOT COOKCC_JAR)
        message (FATAL_ERROR "cookcc_generate: set COOKCC_JAR to the CookCC jar (1.0.0 or newer)")
    endif ()

    get_filename_component (grammar "${arg_GRAMMAR}" ABSOLUTE)
    get_filename_component (output "${arg_OUTPUT}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_BINARY_DIR}")
    get_filename_component (output_dir "${output}" DIRECTORY)
    get_filename_component (output_name "${output}" NAME)
    if (NOT EXISTS "${grammar}")
        message (FATAL_ERROR "cookcc_generate: there is no file '${grammar}'")
    endif ()

    if (TARGET cookcc-cpp)
        set (tool cookcc-cpp)
    elseif (TARGET cookcc::cookcc-cpp)
        set (tool cookcc::cookcc-cpp)
    else ()
        message (FATAL_ERROR "cookcc_generate: the cookcc-cpp tool is not part of this build; use "
                             "find_package (cookcc-cpp) or add_subdirectory ()")
    endif ()

    set (flags)
    if (arg_LEXER_TABLE)
        list (APPEND flags --lexer-table "${arg_LEXER_TABLE}")
    endif ()
    if (arg_PARSER_TABLE)
        list (APPEND flags --parser-table "${arg_PARSER_TABLE}")
    endif ()

    # what the target's own sources are compiled with; an INTERFACE library has only the INTERFACE
    # properties
    get_target_property (type "${arg_TARGET}" TYPE)
    if (type STREQUAL "INTERFACE_LIBRARY")
        set (prefix INTERFACE_)
        set (scope INTERFACE)
    elseif (type STREQUAL "EXECUTABLE")
        set (prefix)
        set (scope PRIVATE)
    else ()
        # whoever uses the library may include the grammar
        set (prefix)
        set (scope PUBLIC)
    endif ()
    target_include_directories ("${arg_TARGET}" ${scope} "$<BUILD_INTERFACE:${output_dir}>")
    set (dirs "$<TARGET_PROPERTY:${arg_TARGET},${prefix}INCLUDE_DIRECTORIES>")
    set (macros "$<TARGET_PROPERTY:${arg_TARGET},${prefix}COMPILE_DEFINITIONS>")
    list (APPEND flags "$<$<BOOL:${dirs}>:-I$<JOIN:${dirs},;-I>>"
                       "$<$<BOOL:${macros}>:-D$<JOIN:${macros},;-D>>")
    get_target_property (standard "${arg_TARGET}" CXX_STANDARD)
    if (standard AND standard GREATER_EQUAL 17 AND standard LESS 98)
        list (APPEND flags "-std=c++${standard}")
    endif ()
    if (arg_FLAGS)
        list (APPEND flags ${arg_FLAGS})
    endif ()

    # The tool leaves the header alone when nothing changes in it, so that what includes it is not
    # compiled again. The stamp tells the build that the tool ran.
    string (MD5 id "${output}")
    string (SUBSTRING "${id}" 0 8 id)
    set (stamp "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/cookcc-${output_name}-${id}.stamp")
    add_custom_command (
        OUTPUT "${stamp}"
        BYPRODUCTS "${output}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${output_dir}"
        COMMAND ${tool} --cookcc-jar "${COOKCC_JAR}" --keep-grammar -o "${output}" "${grammar}"
                "${flags}"
        COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}"
        DEPENDS "${grammar}" "${COOKCC_JAR}" ${tool} ${arg_DEPENDS}
        COMMENT "Generating ${output_name} from ${arg_GRAMMAR}"
        COMMAND_EXPAND_LISTS
        VERBATIM)
    set (generate "${arg_TARGET}-cookcc-${id}")
    add_custom_target (${generate} DEPENDS "${stamp}")
    add_dependencies ("${arg_TARGET}" ${generate})

    # the warnings about tags the compiler does not know (DESIGN.md section 6)
    set (no_warning)
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        if (CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 12)
            set (no_warning "-Wno-attributes=cookcc::")
        else ()
            set (no_warning "-Wno-attributes")
        endif ()
    elseif (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        set (no_warning "-Wno-unknown-attributes")
    elseif (MSVC)
        set (no_warning "/wd5030")
    endif ()
    if (arg_SOURCES AND no_warning)
        set_property (SOURCE ${arg_SOURCES} APPEND PROPERTY COMPILE_OPTIONS "${no_warning}")
    elseif (no_warning)
        target_compile_options ("${arg_TARGET}" ${scope}
                                "$<BUILD_INTERFACE:$<$<COMPILE_LANGUAGE:CXX>:${no_warning}>>")
    endif ()
endfunction ()
