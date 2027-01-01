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

# One case of how cookcc-cpp writes the output and adds its #include to the grammar file. The
# grammars are copied to WORK first: the tool edits them.
#
#   cmake -DTOOL=<cookcc-cpp> -DJAR=<jar> -DTESTS=<tests dir> -DWORK=<dir> -DCASE=<case>
#         -P output.cmake
#
# CASE is the name of a <case>.hpp with a <case>.expected (the file after the #include is added),
# or one of: other_path, relative_dir, unreachable, keep_grammar, other_class, moved, not_ours,
# old_header, dash_o, read_only, no_base, no_base_include, no_base_derived, no_base_old,
# no_base_no_include, parse_error, left_out, other_option, spelling, no_grammar,
# unreadable.

file (REMOVE_RECURSE "${WORK}")
file (MAKE_DIRECTORY "${WORK}")
set (dir "${TESTS}/output")

# runs the tool on WORK/<grammar>; ARGN are more arguments
function (run grammar expect_code expect_message)
    execute_process (
        COMMAND "${TOOL}" --cookcc-jar "${JAR}" ${ARGN} "${grammar}"
        WORKING_DIRECTORY "${WORK}"
        RESULT_VARIABLE code
        OUTPUT_VARIABLE out
        ERROR_VARIABLE err)
    if (NOT code EQUAL expect_code)
        message (FATAL_ERROR "exit code ${code}, not ${expect_code}:\n${out}${err}")
    endif ()
    if (NOT "${out}${err}" MATCHES "${expect_message}")
        message (FATAL_ERROR "no '${expect_message}' in:\n${out}${err}")
    endif ()
    set (output "${out}${err}" PARENT_SCOPE)
endfunction ()

function (same_file actual expected)
    execute_process (COMMAND "${CMAKE_COMMAND}" -E compare_files "${actual}" "${expected}"
                     RESULT_VARIABLE different)
    if (different)
        file (READ "${actual}" text)
        message (FATAL_ERROR "${actual} differs from ${expected}:\n${text}")
    endif ()
endfunction ()

function (read_only file)
    file (CHMOD "${file}" PERMISSIONS OWNER_READ GROUP_READ WORLD_READ)
endfunction ()

function (copy name as)
    file (COPY_FILE "${dir}/${name}" "${WORK}/${as}")
endfunction ()

set (header "${WORK}/calc_lexer.h")

if (EXISTS "${dir}/${CASE}.expected")
    # the #include is added; a second run changes nothing, so it writes nothing
    copy (${CASE}.hpp ${CASE}.hpp)
    run (${CASE}.hpp 0 "${CASE}.hpp:[0-9]+:1: note: added #include \"calc_lexer.h\"")
    same_file ("${WORK}/${CASE}.hpp" "${dir}/${CASE}.expected")
    file (READ "${header}" text)
    if (NOT text MATCHES "\n// cookcc-cpp class: (outer::inner::)?Calc\n// cookcc-cpp source: ${CASE}.hpp\n")
        message (FATAL_ERROR "the header does not name the class and its source:\n${text}")
    endif ()
    read_only ("${WORK}/${CASE}.hpp")
    read_only ("${header}")
    run (${CASE}.hpp 0 "")
    if (output MATCHES "note:")
        message (FATAL_ERROR "the second run changed something:\n${output}")
    endif ()
    same_file ("${WORK}/${CASE}.hpp" "${dir}/${CASE}.expected")

elseif (CASE STREQUAL "other_path")
    # #include <x/calc_lexer.h> counts as including gen/x/calc_lexer.h
    file (MAKE_DIRECTORY "${WORK}/gen/x")
    copy (other_path.hpp other_path.hpp)
    run (other_path.hpp 0 "" "-I${WORK}/gen")
    same_file ("${WORK}/other_path.hpp" "${dir}/other_path.hpp")
    if (NOT EXISTS "${WORK}/gen/x/calc_lexer.h")
        message (FATAL_ERROR "no gen/x/calc_lexer.h")
    endif ()

elseif (CASE STREQUAL "relative_dir")
    # the same before gen/x/calc_lexer.h exists, with a relative -I
    file (MAKE_DIRECTORY "${WORK}/gen/x")
    copy (other_path.hpp other_path.hpp)
    run (other_path.hpp 0 "" -Igen)
    if (NOT EXISTS "${WORK}/gen/x/calc_lexer.h")
        message (FATAL_ERROR "no gen/x/calc_lexer.h")
    endif ()

elseif (CASE STREQUAL "unreachable")
    # an #include of the output that no include directory leads to
    copy (other_path.hpp other_path.hpp)
    run (other_path.hpp 1 "other_path.hpp:[0-9]+:1: note: this includes the output, '[^']*gen/x/calc_lexer.h', but no include directory leads there: add one with -I, or change the #include")
    if (NOT output MATCHES "error: 'x/calc_lexer.h' file not found")
        message (FATAL_ERROR "no error from clang:\n${output}")
    endif ()

elseif (CASE STREQUAL "keep_grammar")
    # a build does not change the grammar, and writes nothing without the #include
    copy (no_include.hpp calc.hpp)
    run (calc.hpp 1 "calc.hpp:[0-9]+:1: error: the grammar does not include its output; add #include \"calc_lexer.h\" above this line" --keep-grammar)
    same_file ("${WORK}/calc.hpp" "${dir}/no_include.hpp")
    if (EXISTS "${header}")
        message (FATAL_ERROR "a header was written")
    endif ()
    copy (after_include.expected with.hpp)
    run (with.hpp 0 "" --keep-grammar)
    if (NOT EXISTS "${header}")
        message (FATAL_ERROR "no header")
    endif ()

elseif (CASE STREQUAL "other_class")
    # two grammar classes cannot share one output
    copy (after_include.expected calc.hpp)
    run (calc.hpp 0 "")
    file (READ "${header}" before)
    copy (other_class.hpp other.hpp)
    run (other.hpp 1
         "other.hpp:5:[0-9]+: error: 'calc_lexer.h' was generated for class 'Calc' from calc.hpp; two grammar classes cannot share one output")
    file (READ "${header}" after)
    if (NOT before STREQUAL after)
        message (FATAL_ERROR "the header was replaced")
    endif ()
    same_file ("${WORK}/other.hpp" "${dir}/other_class.hpp")

elseif (CASE STREQUAL "moved")
    # the same class from another file is only a warning, and once
    copy (after_include.expected calc.hpp)
    run (calc.hpp 0 "")
    file (RENAME "${WORK}/calc.hpp" "${WORK}/moved.hpp")
    run (moved.hpp 0 "moved.hpp:[0-9]+:[0-9]+: warning: 'calc_lexer.h' was generated from calc.hpp, now from moved.hpp")
    run (moved.hpp 0 "")
    if (output MATCHES "generated from")
        message (FATAL_ERROR "the warning came again:\n${output}")
    endif ()

elseif (CASE STREQUAL "not_ours")
    # a file cookcc-cpp did not write stays as it is, and so does the grammar
    file (WRITE "${header}" "// my own file\n")
    copy (no_include.hpp calc.hpp)
    run (calc.hpp 1 "calc.hpp:[0-9]+:[0-9]+: error: '[^']*calc_lexer.h' exists and was not written by cookcc-cpp")
    file (READ "${header}" text)
    if (NOT text STREQUAL "// my own file\n")
        message (FATAL_ERROR "the file was replaced:\n${text}")
    endif ()
    same_file ("${WORK}/calc.hpp" "${dir}/no_include.hpp")

elseif (CASE STREQUAL "old_header")
    # a header of cookcc-cpp that names no class, from before, is replaced
    file (WRITE "${header}" "// cookcc-cpp\n// cookcc-cpp base: OldName\n#error old\n")
    copy (after_include.expected calc.hpp)
    run (calc.hpp 0 "")
    file (READ "${header}" text)
    if (NOT text MATCHES "\n// cookcc-cpp base: CalcLexer\n" OR NOT text MATCHES "yyLex")
        message (FATAL_ERROR "not the generated header:\n${text}")
    endif ()

elseif (CASE STREQUAL "dash_o")
    # -o names the output instead of the option
    file (MAKE_DIRECTORY "${WORK}/sub")
    copy (no_include.hpp calc.hpp)
    run (calc.hpp 0 "calc.hpp:3:1: note: added #include \"sub/mine.h\"" -o sub/mine.h)
    if (NOT EXISTS "${WORK}/sub/mine.h" OR EXISTS "${header}")
        message (FATAL_ERROR "not written to sub/mine.h alone")
    endif ()
    file (READ "${WORK}/calc.hpp" text)
    if (NOT text MATCHES "\n#include \"sub/mine.h\"\nclass ")
        message (FATAL_ERROR "no #include of sub/mine.h:\n${text}")
    endif ()

elseif (CASE STREQUAL "read_only")
    # the header is written; the grammar cannot be changed
    copy (no_include.hpp calc.hpp)
    read_only ("${WORK}/calc.hpp")
    run (calc.hpp 1 "calc.hpp:3:1: error: cannot add #include \"calc_lexer.h\" here: [^;]+; add it yourself")
    if (NOT EXISTS "${header}")
        message (FATAL_ERROR "the header was not written")
    endif ()
    same_file ("${WORK}/calc.hpp" "${dir}/no_include.hpp")

elseif (CASE STREQUAL "no_base")
    # writing code needs the base class name
    copy (no_base.hpp calc.hpp)
    run (calc.hpp 1
         "calc.hpp:3:[0-9]+: error: the generated base class needs a name: \\[\\[cookcc::option \\(base = CalcBase\\)\\]\\]")
    if (EXISTS "${header}")
        message (FATAL_ERROR "a header was written without a base class name")
    endif ()

elseif (CASE STREQUAL "no_base_include")
    # the same when the grammar includes the output before it is written
    copy (no_base_include.hpp calc.hpp)
    run (calc.hpp 1
         "calc.hpp:5:[0-9]+: error: the generated base class needs a name: \\[\\[cookcc::option \\(base = CalcBase\\)\\]\\]")
    if (output MATCHES "not found")
        message (FATAL_ERROR "the output is not found:\n${output}")
    endif ()
    if (EXISTS "${header}")
        message (FATAL_ERROR "a header was written without a base class name")
    endif ()

elseif (CASE STREQUAL "no_base_derived")
    # and the class derives from the base that is not written
    file (READ "${dir}/no_base_include.hpp" text)
    string (REPLACE "\nCalc\n" "\nCalc : public CalcBase<Calc>\n" text "${text}")
    file (WRITE "${WORK}/calc.hpp" "${text}")
    run (calc.hpp 1
         "calc.hpp:3:1: note: this includes the output, which is not written yet; the tool stands in for it only when the grammar class names its base class: \\[\\[cookcc::option \\(base = Name\\)\\]\\]")

elseif (CASE STREQUAL "no_base_old")
    # the same, but the output is there: it is read as it is, and there is no note
    file (READ "${dir}/no_base_include.hpp" text)
    string (REPLACE "\nCalc\n" "\nCalc : public CalcBase<Calc>\n" text "${text}")
    file (WRITE "${WORK}/calc.hpp" "${text}")
    file (WRITE "${header}" "// not a generated header\n")
    run (calc.hpp 1 "calc.hpp:6:[0-9]+: error: [^\n]*CalcBase")
    if (output MATCHES "note: this includes the output")
        message (FATAL_ERROR "a note about the output:\n${output}")
    endif ()

elseif (CASE STREQUAL "no_base_no_include")
    # no base, no #include of the output, and a class that derives from the base
    file (READ "${dir}/no_base.hpp" text)
    string (REPLACE "\nCalc\n" "\nCalc : public CalcBase<Calc>\n" text "${text}")
    file (WRITE "${WORK}/calc.hpp" "${text}")
    run (calc.hpp 1 "calc.hpp:4:[0-9]+: error: [^\n]*CalcBase")
    if (output MATCHES "note: this includes the output")
        message (FATAL_ERROR "a note about the output:\n${output}")
    endif ()

elseif (CASE STREQUAL "parse_error")
    # an error in a grammar that names its base: the stand-in is found, so there is no note
    file (READ "${dir}/no_base_include.hpp" text)
    string (REPLACE "(output = " "(base = CalcBase, output = " text "${text}")
    string (REPLACE "\nCalc\n" "\nCalc : public CalcBase<Calc>\n" text "${text}")
    string (REPLACE "void number () {}" "void number () {}\n    Unknown member;" text "${text}")
    file (WRITE "${WORK}/calc.hpp" "${text}")
    run (calc.hpp 1 "calc.hpp:11:[0-9]+: error: unknown type name 'Unknown'")
    if (output MATCHES "note: this includes the output")
        message (FATAL_ERROR "a note about the output:\n${output}")
    endif ()

elseif (CASE STREQUAL "left_out")
    # an old class in #if 0 does not name the output
    file (READ "${dir}/after_include.expected" text)
    string (REPLACE "calc_lexer.h" "old.h" old "${text}")
    file (WRITE "${WORK}/calc.hpp" "#if 0\n${old}#endif\n${text}")
    run (calc.hpp 0 "")
    if (NOT EXISTS "${header}" OR EXISTS "${WORK}/old.h")
        message (FATAL_ERROR "not written to calc_lexer.h alone")
    endif ()

elseif (CASE STREQUAL "other_option")
    # a macro from another file leaves the old class out, so the tool finds its output first
    file (READ "${dir}/after_include.expected" text)
    string (REPLACE "calc_lexer.h" "old.h" old "${text}")
    file (WRITE "${WORK}/config.h" "#define USE_OLD 0\n")
    # another name of the same file is no conflict
    string (REPLACE "calc_lexer.h" "./calc_lexer.h" same "${text}")
    file (WRITE "${WORK}/calc.hpp"
          "#include \"config.h\"\n#if USE_OLD\n${same}#endif\n${text}")
    run (calc.hpp 0 "")
    file (WRITE "${WORK}/calc.hpp"
          "#include \"config.h\"\n#if USE_OLD\n${old}#endif\n${text}")
    # -o says which one it is
    run (calc.hpp 0 "" -o calc_lexer.h)
    run (calc.hpp 1 "error: the output of the grammar class is 'calc_lexer.h', but 'old.h' was found first in the file; remove any other \\[\\[cookcc::option\\]\\], or name the output with -o")
    if (EXISTS "${WORK}/old.h")
        message (FATAL_ERROR "old.h was written")
    endif ()
    file (READ "${header}" text)
    if (NOT text MATCHES "yyLex" OR EXISTS "${WORK}/old.h")
        message (FATAL_ERROR "not written to calc_lexer.h alone")
    endif ()
    # a macro does not write tags
    file (READ "${dir}/after_include.expected" text)
    file (WRITE "${WORK}/calc.hpp"
          "#define OLD [[cookcc::option (base = Old, output = \"old.h\")]]\n${text}")
    file (REMOVE "${header}")
    run (calc.hpp 0 "")

elseif (CASE STREQUAL "no_grammar")
    # a file that does not exist, a directory, an empty file, and one that fails when it is read
    run (none.hpp 1 "^cookcc-cpp: error: cannot read 'none.hpp'\n$")
    file (MAKE_DIRECTORY "${WORK}/dir.hpp")
    run (dir.hpp 1 "^cookcc-cpp: error: cannot read 'dir.hpp'\n$")
    file (WRITE "${WORK}/empty.hpp" "")
    run (empty.hpp 1 "^cookcc-cpp: error: no output file")
    if (CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux" AND EXISTS "/proc/self/mem")
        run (/proc/self/mem 1 "^cookcc-cpp: error: cannot read '/proc/self/mem'\n$")
    endif ()

elseif (CASE STREQUAL "unreadable")
    # an output that cannot be read may be a file of the user, so it stays; on Windows, and for root,
    # it can be read
    file (READ "${dir}/after_include.expected" text)
    file (WRITE "${WORK}/calc.hpp" "${text}")
    file (WRITE "${WORK}/calc_lexer.h" "mine\n")
    file (CHMOD "${WORK}/calc_lexer.h" PERMISSIONS OWNER_WRITE)
    run (calc.hpp 1 "cannot read '[^\n]*calc_lexer.h'|was not written by cookcc-cpp")
    # file (CHMOD) does not find a file that it cannot read
    if (NOT CMAKE_HOST_WIN32)
        execute_process (COMMAND chmod u+r "${WORK}/calc_lexer.h")
    endif ()
    file (READ "${WORK}/calc_lexer.h" text)
    if (NOT text STREQUAL "mine\n")
        message (FATAL_ERROR "replaced with:\n${text}")
    endif ()

elseif (CASE STREQUAL "spelling")
    # the ways to write the same strings
    file (READ "${dir}/after_include.expected" text)
    foreach (output [["calc_" "lexer.h"]] [[R"(calc_lexer.h)"]] [[u8"calc_lexer.h"]]
                    [["calc\x5flexer.h"]] [[/* a */ "calc_" /* b */ "lexer.h"]])
        string (REPLACE "output = \"calc_lexer.h\"" "output = ${output}" other "${text}")
        if (other STREQUAL text)
            message (FATAL_ERROR "no output in the grammar")
        endif ()
        file (WRITE "${WORK}/calc.hpp" "${other}")
        file (REMOVE "${header}")
        run (calc.hpp 0 "")
        if (NOT EXISTS "${header}")
            message (FATAL_ERROR "not written to calc_lexer.h for ${output}")
        endif ()
    endforeach ()

else ()
    message (FATAL_ERROR "unknown case '${CASE}'")
endif ()
