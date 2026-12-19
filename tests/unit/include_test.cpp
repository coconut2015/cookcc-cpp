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
