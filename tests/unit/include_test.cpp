/*
 * Copyright (c) 2026, Heng Yuan
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "output/include.hpp"

#include <doctest.h>

#include <algorithm>
#include <string>
#include <utility>

using namespace cookcc::output;

TEST_CASE ("findIncludes gives the paths and lines of the file name")
{
    const std::string text = "#include <string>\n"
                             "#if X\n"
                             "#  include \"gen/calc.h\"\n"
                             "#endif\n"
                             "// #include \"calc.h\"\n"
                             "#include <calc.h> // twice\n"
                             "#include \"mycalc.h\"\n";
    std::vector<Include> found = findIncludes (text, "calc.h", false);
    REQUIRE (found.size () == 2);
    CHECK (found[0].path == "gen/calc.h");
    CHECK (found[0].line == 3);
    CHECK (found[1].path == "calc.h");
    CHECK (found[1].line == 6);
    CHECK (findIncludes (text, "other.h", false).empty ());
    CHECK (findIncludes ("", "calc.h", false).empty ());
}

TEST_CASE ("file names can differ in case where the file system ignores it")
{
    const std::string text = "#include \"Calc_Parser.HPP\"\n";
    CHECK (findIncludes (text, "calc_parser.hpp", false).empty ());
    CHECK (findIncludes (text, "calc_parser.hpp", true).size () == 1);
    CHECK (findIncludes (text, "calc_parser.hp", true).empty ());
    CHECK (sameName ("a/B.h", "A/b.h", true));
    CHECK_FALSE (sameName ("a/B.h", "a/b.h", false));
    CHECK_FALSE (sameName ("a.h", "a.hh", true));
}

TEST_CASE ("an #include in a comment or a string is not one")
{
    // each text is before the line with the #include, and the number says whether it counts
    const std::pair<const char*, std::size_t> cases[] = {
        {"", 1},
        {"/*\n", 0},
        {"/*\n*/\n", 1},
        {"/* a */ /* b\n", 0},
        {"// /*\n", 1},
        {"// a \\\n", 0},
        {"const char* s = \"/*\";\n", 1},
        {"const char* s = \"\\\"/*\";\n", 1},
        {"const char* s = \"a\\\n", 0},
        {"char c = '\"';\n", 1},
        {"int i = 1'000; /*\n", 0},
        {"double d = 0x1.f'fp0; /*\n", 0},
        {"const char* s = R\"(\n", 0},
        {"const char* s = R\"x(\n)\" /*\n)x\";\n", 1},
        {"const char* s = u8R\"(/*)\";\n", 1},
        {"auto s = LR\"(/*)\" uR\"(/*)\" UR\"(/*)\";\n", 1},
        {"auto s = UR\"(\n", 0},
        {"\t/* a */\t", 1},
        {"int i = 1.5; char c = '/'; /*\n", 0},
        {"const char* s = NOT_R\"(\";\n", 1},
        {"// a \\ \n", 0},
        {"/* a */ /* b */ ", 1},
        {"int i; /* a */ ", 0},
        // a line that goes on with another one is no preprocessor line
        {"#define S \"a\\\n\" ", 0},
        {"#define S \\\n", 0},
        {"#define S \\ \n", 0},
        {"#define S \\\n  1\n", 1},
        {"#define S /* a\n*/ ", 0},
        {"\\\n", 1},
        // a quote that does not end, as in #error
        {"#error don't\n", 1}};
    for (const auto& c : cases)
    {
        const std::string before = c.first;
        CAPTURE (before);
        CHECK (findIncludes (before + "#include \"a.h\"\n", "a.h", false).size () == c.second);
    }
}

TEST_CASE ("addInclude puts the #include outside comments")
{
    const std::string line = "#include \"a.h\"\n";
    // what is before it, and what is after it
    const std::pair<std::string, std::string> cases[] = {
        {"", "class A;\n"},
        {"int i;\n", "class A;\n"},
        {"int i;\n", "/*\n  a\n\n  b\n*/\nclass A;\n"},
        {"int i;\n", "/*\n  a\n*/ class A;\n"},
        {"int i;\n", "// a\n/* b\n */\nclass A;\n"},
        {"/*\n  a */ int i;\n", "class A;\n"},
        {"#pragma once /* a\n  b */\n", "class A;\n"},
        {"#pragma once\n", "/* a\n  b */\nclass A;\n"},
        {"int i; /* a\n  b */\n", "class A;\n"},
        {"#include <b> /* c\n  d */\n", "class A;\n"},
        {"", "#include <b> /* c\n  d */ class A;\n"},
        {"", "/* a\n*/ #include <b> /* c\n*/ class A;\n"},
        {"#include <b> // c \\ \n  d\n", "class A;\n"},
        {"/* a */ #include <b> \\\n// c\n", "class A;\n"},
        {"int i;\n", "/* a */\n\t// b\nclass A;\n"},
        {"#define B \\\n  // c\n", "class A;\n"},
        {"/* a */ #ifndef A_H\n/* b */ #define A_H\n", "class A;\n#endif\n"},
        {"#include <b>\n", "/* c\n  d */\nclass A;\n"},
        {"const char* s = \"/*\";\n", "class A;\n"}};
    for (const auto& c : cases)
    {
        const std::string& before = c.first;
        const std::string& after = c.second;
        const std::string text = before + after;
        CAPTURE (text);
        const std::string toClass = text.substr (0, text.find ("class A;"));
        unsigned classLine = (unsigned)std::count (toClass.begin (), toClass.end (), '\n') + 1;
        AddedInclude added = addInclude (text, "a.h", classLine);
        CHECK (added.text == before + line + after);
        CHECK (added.line == (unsigned)std::count (before.begin (), before.end (), '\n') + 1);
        // and the next run finds it
        CHECK (findIncludes (added.text, "a.h", false).size () == 1);
    }
}

TEST_CASE ("addInclude at the end of a file, and after a line that is not there")
{
    CHECK (addInclude ("int i;", "a.h", 5).text == "int i;\n#include \"a.h\"\n");
    CHECK (addInclude ("", "a.h", 0).text == "#include \"a.h\"\n");
    // the whole file is an open comment
    CHECK (addInclude ("/* a\n", "a.h", 5).text == "#include \"a.h\"\n/* a\n");
}
