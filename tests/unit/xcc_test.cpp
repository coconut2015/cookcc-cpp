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
#include "xcc/writer.hpp"

#include <doctest.h>

#include <string>

using namespace cookcc;

// Latin-1 file names on Linux, and the ANSI code page on Windows
TEST_CASE ("a file name that is not UTF-8 does not break the .xcc")
{
    model::Grammar grammar;
    grammar.className = grammar.qualifiedName = "Calc";
    grammar.pos.line = 1;
    xcc::XccDocument doc;
    Diagnostics diags;

    grammar.pos.file = "caf\xe9.hpp";
    REQUIRE (xcc::writeXcc (grammar, doc, diags));
    CHECK (doc.text.find ("caf?.hpp") != std::string::npos);
    CHECK (doc.text.find ('\xe9') == std::string::npos);

    // XML has no U+FFFF
    doc = {};
    grammar.pos.file = "a\xef\xbf\xbf.hpp";
    REQUIRE (xcc::writeXcc (grammar, doc, diags));
    CHECK (doc.text.find ("a?.hpp") != std::string::npos);

    // UTF-8 stays
    doc = {};
    grammar.pos.file = "caf\xc3\xa9.hpp";
    REQUIRE (xcc::writeXcc (grammar, doc, diags));
    CHECK (doc.text.find ("caf\xc3\xa9.hpp") != std::string::npos);
}
