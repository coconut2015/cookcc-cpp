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
    unit/ast_test.cpp
    unit/include_test.cpp
    unit/libclang_test.cpp
    unit/tags_test.cpp
    unit/utf8_test.cpp
    unit/xcc_test.cpp
    unit/xtx_test.cpp)
target_include_directories (unit_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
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
                          -DWORK=${CMAKE_CURRENT_BINARY_DIR}/${dir}
                          -DJAR=${COOKCC_JAR} -P ${CMAKE_CURRENT_SOURCE_DIR}/run_golden.cmake)
    endforeach ()
endfunction ()

# C++ grammar to model, and the reader's errors
add_golden_tests (grammar model)

# through CookCC: .xcc out, XTX in, and CookCC's messages at the C++ tags; needs the jar
# (COOKCC_JAR is a cache variable of cmake/CookCC.cmake)
if (COOKCC_JAR)
    add_golden_tests (xtx xtx)

    # a CookCC from before XTX, played by a java that answers as it does
    add_test (NAME xtx.old_cookcc
              COMMAND "${CMAKE_COMMAND}" -DTOOL=$<TARGET_FILE:cookcc-cpp>
                      -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/xtx -DJAR=${COOKCC_JAR}
                      -DWORK=${CMAKE_CURRENT_BINARY_DIR}/old_cookcc
                      -P ${CMAKE_CURRENT_SOURCE_DIR}/xtx/old_cookcc.cmake)

    # generated lexers against the output of CookCC's Java lexers (tests/lexer/README.md), in
    # each table format: <dir> <grammar> <class> <input>
    set (COOKCC_TEST_CXXFLAGS "" CACHE STRING
         "Extra flags for compiling the generated code in the tests, such as -stdlib=libc++")
    if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        # and the comments of the generated code have to match it
        set (unknown_attributes
             "-Wno-unknown-attributes -Wdocumentation -Wdocumentation-unknown-command")
    elseif (MSVC)
        set (unknown_attributes /wd5030)
    else ()
        set (unknown_attributes -Wno-attributes)
    endif ()
    set (lexer_tests
        "api api Api test.input"
        "api view View test.input"
        "api tokentext TokenText none"
        "api novalue NoValue none"
        "api unmatched Unmatched unmatched.input"
        "manystates manystates ManyStates test.input"
        # the examples of the user guide, docs_src/
        "../docs wordcount WordCount wordcount.input"
        "../docs tokens TokensMain tokens.input"
        "../docs comments Comments comments.input"
        "../docs settings Settings settings.input"
        "../docs utf8names Utf8Names utf8names.input"
        "c c CLexer test.input"
        "trail trail1 Trail1 test.input"
        "trail trail2 Trail2 test.input"
        "trail trail3 Trail3 test.input"
        "states fileheader FileHeader test.input"
        "states names Names names.input"
        "longtokens longtokens LongTokens longtokens.input"
        "longtokens longlines LongLines longlines.input"
        "longtokens places Places none"
        "longtokens placesline PlacesLine none"
        "states tight Tight test.input"
        "vartrail vartrail VarTrail vartrail.input"
        "vartrail emptyhead EmptyHead emptyhead.input"
        "group group Group test.input"
        "bol bol1 Bol1 test.input"
        "bol bol2 Bol2 test.input"
        "bol bol3 Bol3 test.input"
        "bol emptymatch EmptyMatch none"
        "bol wrapbol WrapBol none"
        "bol setbol SetBol none"
        "bol readerror ReadError none"
        "bol readavail ReadAvail none"
        "bol wraperror WrapError none"
        "bol textbol TextBol none"
        "escape backslash Backslash backslash.input"
        "escape classes Classes classes.input"
        "backup backup Backup backup.input"
        "backup gaps Gaps backup.input"
        "eof eof1 Eof1 test.input"
        "eof eof2 Eof2 test.input"
        "linemode linemode1 LineMode1 linemode1.input"
        "linemode linemode2 LineMode2 linemode2.input"
        "linemode linemode3 LineMode3 linemode3.input"
        "yywrap yywrap YyWrap test.input"
        "yywrap nested Nested none"
        "yywrap wrapinside WrapInside none"
        "yywrap wrapstate WrapState none"
        "yywrap wrapstatebol WrapStateBOL none"
        "pushinput pushinput PushInput test.input"
        "pushinput linemode LineModePush linemode.input"
        "pushinput popinput PopInput popinput.input"
        "pushinput pushfirst PushFirst pushfirst.input"
        "position position Position position.input"
        "position poslines PosLines poslines.input"
        "position reset Reset reset.input"
        "position random RandomPos none"
        "position randomline RandomLine none"
        "utf8 utf8 Utf8 utf8.input"
        "utf8 utf8case Utf8Case utf8case.input"
        "utf8 utf8pos Utf8Pos none")
    foreach (entry ${lexer_tests})
        separate_arguments (entry)
        list (GET entry 0 dir)
        list (GET entry 1 name)
        list (GET entry 2 class)
        list (GET entry 3 input)
        foreach (table full ecs compressed)
            # long_tokens is on by default
            set (contains "yySkipSame")
            if (name STREQUAL "manystates" AND table STREQUAL "full")
                # what this grammar is for: more than 65535 entries
                set (contains "std::uint32_t yy_next[]")
            endif ()
            add_test (NAME lexer.${name}.${table}
                      COMMAND "${CMAKE_COMMAND}" -DTOOL=$<TARGET_FILE:cookcc-cpp>
                              -DJAR=${COOKCC_JAR} -DCXX=${CMAKE_CXX_COMPILER} "-DMSVC=${MSVC}"
                              "-DCXXFLAGS=${unknown_attributes} ${COOKCC_TEST_CXXFLAGS}"
                              -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/lexer/${dir} -DNAME=${name}
                              -DCLASS=${class} -DINPUT=${input} -DTABLE=${table}
                              "-DCONTAINS=${contains}"
                              -DWORK=${CMAKE_CURRENT_BINARY_DIR}/lexer/${name}.${table}
                              -P ${CMAKE_CURRENT_SOURCE_DIR}/lexer/run_lexer.cmake)
        endforeach ()
        # --no-long-tokens changes only the speed
        add_test (NAME lexer.${name}.plain
                  COMMAND "${CMAKE_COMMAND}" -DTOOL=$<TARGET_FILE:cookcc-cpp>
                          -DJAR=${COOKCC_JAR} -DCXX=${CMAKE_CXX_COMPILER} "-DMSVC=${MSVC}"
                          "-DCXXFLAGS=${unknown_attributes} ${COOKCC_TEST_CXXFLAGS}"
                          -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/lexer/${dir} -DNAME=${name}
                          -DCLASS=${class} -DINPUT=${input} -DTABLE=ecs
                          -DTOOLFLAGS=--no-long-tokens -DLACKS=yySkipSame
                          -DWORK=${CMAKE_CURRENT_BINARY_DIR}/lexer/${name}.plain
                          -P ${CMAKE_CURRENT_SOURCE_DIR}/lexer/run_lexer.cmake)
    endforeach ()

    # a few grammars again with a buffer of 1, 3 and 7 chars, so that tokens cross refills, from
    # memory, and with --no-long-tokens and a buffer of 7 chars: <dir> <grammar> <class> <input>
    set (lexer_buffer_tests
        "c c CLexer test.input"
        "states tight Tight test.input"
        "vartrail vartrail VarTrail vartrail.input"
        "linemode linemode2 LineMode2 linemode2.input"
        "group group Group test.input"
        "backup backup Backup backup.input"
        "backup gaps Gaps backup.input"
        "bol bol2 Bol2 test.input"
        "longtokens longtokens LongTokens longtokens.input"
        "longtokens longlines LongLines longlines.input"
        "utf8 utf8 Utf8 utf8.input")
    foreach (entry ${lexer_buffer_tests})
        separate_arguments (entry)
        list (GET entry 0 dir)
        list (GET entry 1 name)
        list (GET entry 2 class)
        list (GET entry 3 input)
        foreach (variant buf1 buf3 buf7 mem plain7)
            set (tool_flags "")
            set (lacks "")
            if (variant STREQUAL "mem")
                set (args "0 mem")
            elseif (variant STREQUAL "plain7")
                set (args 7)
                set (tool_flags --no-long-tokens)
                set (lacks yySkipSame)
            else ()
                string (SUBSTRING "${variant}" 3 -1 args)
            endif ()
            add_test (NAME lexer.${name}.${variant}
                      COMMAND "${CMAKE_COMMAND}" -DTOOL=$<TARGET_FILE:cookcc-cpp>
                              -DJAR=${COOKCC_JAR} -DCXX=${CMAKE_CXX_COMPILER} "-DMSVC=${MSVC}"
                              "-DCXXFLAGS=${unknown_attributes} ${COOKCC_TEST_CXXFLAGS}"
                              -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/lexer/${dir} -DNAME=${name}
                              -DCLASS=${class} -DINPUT=${input} -DTABLE=compressed
                              "-DARGS=${args}" "-DTOOLFLAGS=${tool_flags}"
                              "-DLACKS=${lacks}"
                              -DWORK=${CMAKE_CURRENT_BINARY_DIR}/lexer/${name}.${variant}
                              -P ${CMAKE_CURRENT_SOURCE_DIR}/lexer/run_lexer.cmake)
        endforeach ()
    endforeach ()

    # generated parsers against the output of CookCC's Java parsers (tests/parser/README.md), in
    # both table formats: <dir> <grammar> <class> <input>
    set (parser_tests
        "calc calc calc::Calc test.input"
        "error error1 Error1 error1.input"
        "error error2 Error2 error2.input"
        "error error3 Error3 error3.input"
        "error error4 Error4 error4.input"
        "error recovery Recovery none"
        "error errormode ErrorMode none"
        "error dropend DropEnd none"
        "error reserved Reserved none"
        "error lexererror LexerError none"
        "error norecovery NoRecovery none"
        "error expected Expected expected.input"
        "book lr0 Lr0 lr0.input"
        "tokenname tokenname TokenName tokenname.input"
        "ignore calc1 calc1::Calc test.input"
        "ignore calc2 calc2::Calc test.input"
        "ignore calc3 calc3::Calc test.input"
        "ignore calc4 calc4::Calc test.input"
        "ignore capturethrow CaptureThrow none"
        "api reset Reset reset.input"
        "api lookahead Lookahead lookahead.input"
        "api unknown Unknown unknown.input"
        "conflict nonassoc NonAssoc nonassoc.input"
        "conflict dangling Dangling dangling.input"
        "conflict firstlevel FirstLevel none"
        "conflict untagged Untagged none"
        "values values Values values.input"
        "values nolexer outer::inner::NoLexer none"
        "values highchar HighChar none"
        "values unnamed outer::Unnamed none"
        "values constmember ConstMember none"
        "values copyonly CopyOnlyValues none"
        "values places Places none"
        "values writethrough WriteThrough none"
        "values refmethod RefMethod none"
        "values ints Ints none"
        "values intstart IntStart none"
        "values nodes Nodes nodes.input"
        "names names Names names.input"
        "position nodepos NodePos nodepos.input"
        "position sums Sums sums.input"
        "position symbols Symbols none"
        "position spots Spots none"
        # the examples of the user guide, docs_src/
        "../docs lists Lists lists.input"
        "../docs recover Recover recover.input"
        "../docs positions Positions positions.input")
    foreach (class Concat1 Concat2 List1 List2 List3 Optional1 Optional2 Optional3 OptionalList1
                   OptionalList2 Or1 Or2 Or3 Or4 Or5 Order1)
        string (TOLOWER ${class} name)
        list (APPEND parser_tests "ext ${name} ${class} ${name}.input")
    endforeach ()
    foreach (entry ${parser_tests})
        separate_arguments (entry)
        list (GET entry 0 dir)
        list (GET entry 1 name)
        list (GET entry 2 class)
        list (GET entry 3 input)
        foreach (table ecs compressed)
            add_test (NAME parser.${name}.${table}
                      COMMAND "${CMAKE_COMMAND}" -DTOOL=$<TARGET_FILE:cookcc-cpp>
                              -DJAR=${COOKCC_JAR} -DCXX=${CMAKE_CXX_COMPILER} "-DMSVC=${MSVC}"
                              "-DCXXFLAGS=${unknown_attributes} ${COOKCC_TEST_CXXFLAGS}"
                              -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/parser/${dir} -DNAME=${name}
                              -DCLASS=${class} -DINPUT=${input} -DTABLE=${table}
                              -DWORK=${CMAKE_CURRENT_BINARY_DIR}/parser/${name}.${table}
                              -P ${CMAKE_CURRENT_SOURCE_DIR}/parser/run_parser.cmake)
        endforeach ()
    endforeach ()

    # errors in the types of values, which come after CookCC has run
    add_golden_tests (parser_errors header)

    # the output file and the #include of it that the tool adds; tests/output/output.cmake
    foreach (case after_include crlf bom ifdef no_include namespace other_path relative_dir
                  unreachable keep_grammar other_class
                  moved not_ours old_header dash_o read_only no_base no_base_include
                  no_base_derived no_base_old no_base_no_include parse_error comment_above left_out
                  other_option spelling unreadable)
        add_test (NAME output.${case}
                  COMMAND "${CMAKE_COMMAND}" -DTOOL=$<TARGET_FILE:cookcc-cpp> -DJAR=${COOKCC_JAR}
                          -DTESTS=${CMAKE_CURRENT_SOURCE_DIR} -DCASE=${case}
                          -DWORK=${CMAKE_CURRENT_BINARY_DIR}/output/${case}
                          -P ${CMAKE_CURRENT_SOURCE_DIR}/output/output.cmake)
    endforeach ()

    # the generated header in examples/calculator is what the tool writes
    add_test (NAME example.generated
              COMMAND "${CMAKE_COMMAND}" -DTOOL=$<TARGET_FILE:cookcc-cpp> -DJAR=${COOKCC_JAR}
                      -DEXAMPLE=${PROJECT_SOURCE_DIR}/examples/calculator
                      -DWORK=${CMAKE_CURRENT_BINARY_DIR}/example
                      -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/generated.cmake)

    # the CMake function and the example; tests/cmake/cmake.cmake
    foreach (case example library operators makefiles duplicate output no_output subdirectory
            fetchcontent)
        add_test (NAME cmake.${case}
                  COMMAND "${CMAKE_COMMAND}" -DSOURCE=${PROJECT_SOURCE_DIR}
                          -DBUILD=${PROJECT_BINARY_DIR} -DCONFIG=$<CONFIG> -DJAR=${COOKCC_JAR}
                          -DGENERATOR=${CMAKE_GENERATOR} -DCXX=${CMAKE_CXX_COMPILER}
                          -DLIBCLANG_ROOT=${LIBCLANG_ROOT}
                          -DWORK=${CMAKE_CURRENT_BINARY_DIR}/cmake/${case} -DCASE=${case}
                          -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/cmake.cmake)
    endforeach ()
else ()
    message (WARNING "COOKCC_JAR is not set: the tests that run CookCC are left out")
endif ()

# a grammar file that cannot be read; this does not need CookCC
add_test (NAME output.no_grammar
          COMMAND "${CMAKE_COMMAND}" -DTOOL=$<TARGET_FILE:cookcc-cpp> -DJAR=none
                  -DTESTS=${CMAKE_CURRENT_SOURCE_DIR} -DCASE=no_grammar
                  -DWORK=${CMAKE_CURRENT_BINARY_DIR}/output/no_grammar
                  -P ${CMAKE_CURRENT_SOURCE_DIR}/output/output.cmake)

# the command line
add_test (NAME cli.version COMMAND cookcc-cpp --version)
set_tests_properties (cli.version PROPERTIES
    PASS_REGULAR_EXPRESSION "^cookcc-cpp ${PROJECT_VERSION}\nlibclang: [^\n]*clang version 22\\.")

add_test (NAME cli.help COMMAND cookcc-cpp --help)
set_tests_properties (cli.help PROPERTIES PASS_REGULAR_EXPRESSION "^Usage: cookcc-cpp ")

# what is printed to stdout cannot be written
if (EXISTS /dev/full)
    foreach (option help version dump-model dump-xcc)
        add_test (NAME cli.full.${option}
                  COMMAND sh -c "\"$1\" --$2 \"$3\" > /dev/full; echo \"exit $?\"" sh
                          $<TARGET_FILE:cookcc-cpp> ${option}
                          ${CMAKE_CURRENT_SOURCE_DIR}/grammar/calculator.hpp)
        set_tests_properties (cli.full.${option} PROPERTIES
            PASS_REGULAR_EXPRESSION "error: cannot write to the standard output: .*exit 1")
    endforeach ()
endif ()

# bad input must fail
add_test (NAME cli.no_args COMMAND cookcc-cpp)
set_tests_properties (cli.no_args PROPERTIES WILL_FAIL ON)

add_test (NAME cli.unknown_option COMMAND cookcc-cpp --no-such-option)
set_tests_properties (cli.unknown_option PROPERTIES WILL_FAIL ON)

add_test (NAME cli.no_output
          COMMAND cookcc-cpp ${CMAKE_CURRENT_SOURCE_DIR}/grammar/calculator.hpp)
set_tests_properties (cli.no_output PROPERTIES
    PASS_REGULAR_EXPRESSION "no output file: name it with \\[\\[cookcc::option \\(output = \"<file>\"\\)\\]\\] on the grammar class, relative to its file")

add_test (NAME cli.bad_lexer_table COMMAND cookcc-cpp --lexer-table dense -o x.hpp grammar.hpp)
set_tests_properties (cli.bad_lexer_table PROPERTIES
    PASS_REGULAR_EXPRESSION "the lexer table format is full, ecs or compressed, not 'dense'")

add_test (NAME cli.bad_parser_table COMMAND cookcc-cpp --parser-table full -o x.hpp grammar.hpp)
set_tests_properties (cli.bad_parser_table PROPERTIES
    PASS_REGULAR_EXPRESSION "the parser table format is ecs or compressed, not 'full'")

# @file: an empty line is skipped, and spaces are a part of the argument
file (WRITE "${CMAKE_CURRENT_BINARY_DIR}/arguments" "--lexer-table\n\na b\n")
add_test (NAME cli.arguments_file COMMAND cookcc-cpp "@${CMAKE_CURRENT_BINARY_DIR}/arguments")
set_tests_properties (cli.arguments_file PROPERTIES
    PASS_REGULAR_EXPRESSION "the lexer table format is full, ecs or compressed, not 'a b'")

add_test (NAME cli.no_arguments_file COMMAND cookcc-cpp @no-such-file)
set_tests_properties (cli.no_arguments_file PROPERTIES
    PASS_REGULAR_EXPRESSION "cannot read 'no-such-file'")

add_test (NAME cli.unknown_option_message COMMAND cookcc-cpp --no-such-option)
set_tests_properties (cli.unknown_option_message PROPERTIES
    PASS_REGULAR_EXPRESSION "unknown option '--no-such-option'")
