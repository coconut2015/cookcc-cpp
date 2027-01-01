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
                     [SOURCES <file>...]
                     [DEPENDS <file>...]
                     [LEXER_TABLE full|ecs|compressed]
                     [PARSER_TABLE ecs|compressed]
                     [LONG_TOKENS ON|OFF]
                     [FLAGS <flag>...])

TARGET    an executable or a library. The header is generated before it is compiled, and its
          include directories, macros and CXX_STANDARD are used to read the grammar. They can be set
          before or after the call.
GRAMMAR   the file with the grammar class. The class names the header to generate, relative to this
          file: [[cookcc::option (base = Name, output = "<file>")]]. The file has to #include the
          header itself: the build never changes it. The header is generated again when this file
          changes. Only one call can generate a header: when several targets use a grammar, put it in
          a library, such as an INTERFACE one, that they link.
SOURCES   the sources that include the grammar. The compiler flag that turns off the warnings about
          the [[cookcc::...]] tags is added to these only; without SOURCES, to the whole target.
DEPENDS   other files that change the grammar, such as headers with macros it uses.
LONG_TOKENS
          ON or OFF: whether the lexer is made faster for long tokens, instead of the long_tokens
          option of the class.
FLAGS     more flags for reading the grammar, such as -std=c++20. The standard is the CXX_STANDARD
          of the target, or C++17.

The directory of cookcc/ast.hpp is added to the include directories of the target.

The CookCC jar is the cache variable COOKCC_JAR, which starts as the environment variable.
]=]

file (TO_CMAKE_PATH "$ENV{COOKCC_JAR}" _cookcc_jar)
set (COOKCC_JAR "${_cookcc_jar}" CACHE FILEPATH "The CookCC jar (1.0.0 or newer)")

# The output option of the grammar class in a file, as an absolute path. The tool may not be built yet
# when CMake needs the name, so this looks in the text for cookcc::option, or for option after "using
# cookcc:". The name can be in several strings, as the compiler joins them.
function (_cookcc_output grammar result)
    file (READ "${grammar}" text)
    # a backslash at the end of a line joins it with the next one
    string (REGEX REPLACE "\\\\\r?\n" "" text "${text}")
    # Leave out the comments, but not what looks like one in a string. Each leaves its first '/', which
    # counts as a space below: in CMake 3.20, \1 has to be a group that always matches.
    string (REGEX REPLACE
            "(\"[^\"\\\n]*(\\\\.[^\"\\\n]*)*\"/?|/)(/[^\n]*|\\*[^*]*\\*+([^/*][^*]*\\*+)*/)?" "\\1"
            text "${text}")
    set (space "[ \t\r\n/]*")
    set (option
         "cookcc${space}::?${space}option${space}\\(([^\"()]|\"[^\"]*\")*output${space}=${space}")
    string (REGEX MATCH "${option}((\"[^\"]*\"${space})+)[,)]" found "${text}")
    string (REGEX REPLACE "\"([^\"]*)\"${space}" "\\1" name "${CMAKE_MATCH_2}")
    string (REPLACE "\\\\" "/" name "${name}")
    if ((NOT found AND text MATCHES "${option}") OR name MATCHES "\\\\")
        message (FATAL_ERROR "cookcc_generate: CMake cannot read the output option of the grammar "
                             "class in '${grammar}'; write its name as a plain string, without a "
                             "prefix, an escape or a macro")
    endif ()
    if (name STREQUAL "")
        message (FATAL_ERROR "cookcc_generate: the grammar class in '${grammar}' does not name the "
                             "header to generate; add output = \"<file>\" to its "
                             "[[cookcc::option (...)]]")
    endif ()
    get_filename_component (dir "${grammar}" DIRECTORY)
    get_filename_component (output "${name}" ABSOLUTE BASE_DIR "${dir}")
    set (${result} "${output}" PARENT_SCOPE)
endfunction ()

function (cookcc_generate)
    cmake_parse_arguments (PARSE_ARGV 0 arg ""
                           "TARGET;GRAMMAR;LEXER_TABLE;PARSER_TABLE;LONG_TOKENS"
                           "SOURCES;DEPENDS;FLAGS")
    if (DEFINED arg_UNPARSED_ARGUMENTS)
        message (FATAL_ERROR "cookcc_generate: unknown arguments: ${arg_UNPARSED_ARGUMENTS}")
    endif ()
    foreach (name TARGET GRAMMAR)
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
    if (NOT EXISTS "${grammar}")
        message (FATAL_ERROR "cookcc_generate: there is no file '${grammar}'")
    endif ()
    _cookcc_output ("${grammar}" output)
    # the option can change
    set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${grammar}")
    get_filename_component (output_dir "${output}" DIRECTORY)
    get_filename_component (output_name "${output}" NAME)

    string (MD5 id "${output}")
    string (SUBSTRING "${id}" 0 8 id)
    get_property (other GLOBAL PROPERTY "cookcc_generate_${id}")
    if (other)
        message (FATAL_ERROR "cookcc_generate: '${output}' is already generated for the target "
                             "'${other}'. To use one grammar in several targets, put it in a "
                             "library that they link; different grammars need different outputs.")
    endif ()
    set_property (GLOBAL PROPERTY "cookcc_generate_${id}" "${arg_TARGET}")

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
    if (DEFINED arg_LONG_TOKENS)
        if (arg_LONG_TOKENS)
            list (APPEND flags --long-tokens)
        else ()
            list (APPEND flags --no-long-tokens)
        endif ()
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
    # cookcc/ast.hpp: next to this file in the source, and in <prefix>/include after an install. The
    # compiler finds the include directory of the system by itself, and libclang may not get it twice.
    get_filename_component (include_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../include" ABSOLUTE)
    if (NOT EXISTS "${include_dir}/cookcc/ast.hpp")
        get_filename_component (include_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../include"
                                ABSOLUTE)
    endif ()
    if (NOT include_dir IN_LIST CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
        target_include_directories ("${arg_TARGET}" ${scope} "$<BUILD_INTERFACE:${include_dir}>")
    endif ()
    set (dirs "$<TARGET_PROPERTY:${arg_TARGET},${prefix}INCLUDE_DIRECTORIES>")
    set (macros "$<TARGET_PROPERTY:${arg_TARGET},${prefix}COMPILE_DEFINITIONS>")
    list (APPEND flags "$<$<BOOL:${dirs}>:-I$<JOIN:${dirs},;-I>>"
                       "$<$<BOOL:${macros}>:-D$<JOIN:${macros},;-D>>")
    set (standard "$<TARGET_PROPERTY:${arg_TARGET},CXX_STANDARD>")
    string (CONCAT modern "$<AND:$<BOOL:${standard}>,$<VERSION_GREATER_EQUAL:${standard},17>,"
                          "$<VERSION_LESS:${standard},98>>")
    list (APPEND flags "$<${modern}:-std=c++${standard}>")
    if (arg_FLAGS)
        list (APPEND flags ${arg_FLAGS})
    endif ()

    # The flags go through a file, with one on each line, because a custom command has no compile
    # language: $<$<COMPILE_LANGUAGE:CXX>:...> would be empty there. CMake writes the file once for
    # each language and only when it changes, and the header is then generated again.
    set (flags_file "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/cookcc-${output_name}-${id}")
    file (GENERATE OUTPUT "${flags_file}-$<CONFIG>-$<COMPILE_LANGUAGE>.flags"
          CONTENT "$<JOIN:$<1:${flags}>,\n>\n")
    set (flags_file "${flags_file}-$<CONFIG>-CXX.flags")

    # The tool leaves the header alone when nothing changes in it, so that what includes it is not
    # compiled again. The stamp tells the build that the tool ran.
    set (stamp "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/cookcc-${output_name}-${id}.stamp")
    set (byproducts BYPRODUCTS "${output}")
    set (missing)
    if (CMAKE_GENERATOR MATCHES "Makefiles")
        # Makefiles know nothing of byproducts, so a deleted header would stay away. This rule has
        # no dependencies, so that it runs only when the header is missing; it does nothing, but
        # make then runs the rule of the stamp as well.
        set (byproducts)
        set (missing "${output}")
        add_custom_command (OUTPUT "${output}" COMMAND "${CMAKE_COMMAND}" -E true COMMENT ""
                            VERBATIM)
    endif ()
    add_custom_command (
        OUTPUT "${stamp}"
        ${byproducts}
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${output_dir}"
        COMMAND ${tool} --cookcc-jar "${COOKCC_JAR}" --keep-grammar "${grammar}"
                "@${flags_file}"
        COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}"
        DEPENDS "${grammar}" "${flags_file}" "${COOKCC_JAR}" ${tool} ${arg_DEPENDS} ${missing}
        COMMENT "Generating ${output_name} from ${arg_GRAMMAR}"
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
