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
#include "reader/libclang.hpp"

#include <doctest.h>

#include <cstring>
#include <string>
#include <vector>

TEST_CASE ("libclang version is 22 or later")
{
    std::string version = cookcc::libclangVersion ();
    INFO ("libclang: ", version);
    CHECK (version.find ("clang version") != std::string::npos);
    CHECK (cookcc::libclangMajorVersion (version) >= 22);
}

TEST_CASE ("libclangMajorVersion")
{
    CHECK (cookcc::libclangMajorVersion ("Ubuntu clang version 22.1.8 (++2026)") == 22);
    CHECK (cookcc::libclangMajorVersion ("clang version 9.0.1") == 9);
    CHECK (cookcc::libclangMajorVersion ("Apple clang version 17.0.0 (clang-1700.0.13.5)") == 17);
    // no version number
    CHECK (cookcc::libclangMajorVersion ("") == 0);
    CHECK (cookcc::libclangMajorVersion ("clang") == 0);
    CHECK (cookcc::libclangMajorVersion ("clang version ") == 0);
    CHECK (cookcc::libclangMajorVersion ("clang version x.1") == 0);
}

TEST_CASE ("checkLibclangVersion refuses libclang older than 22")
{
    CHECK (cookcc::checkLibclangVersion ("Ubuntu clang version 22.1.8 (++2026)") == "");
    CHECK (cookcc::checkLibclangVersion ("clang version 23.0.0") == "");
    CHECK (cookcc::checkLibclangVersion ("Ubuntu clang version 21.1.8 (++2025)") ==
           "cookcc-cpp needs libclang 22 or newer; found 21.1.8");
    CHECK (cookcc::checkLibclangVersion ("clang version 17.0.6") ==
           "cookcc-cpp needs libclang 22 or newer; found 17.0.6");
    CHECK (cookcc::checkLibclangVersion ("something else") ==
           "cookcc-cpp needs libclang 22 or newer; found something else");
    CHECK (cookcc::checkLibclangVersion ("") ==
           "cookcc-cpp needs libclang 22 or newer; found an unknown version");
}

namespace
{
    struct Found
    {
        std::vector<std::string> methods;
        unsigned tokens = 0;
    };

    // Parses code held in memory and collects the methods of its classes.
    Found
    parse (const char* code, unsigned* errors)
    {
        Found found;
        CXIndex index = clang_createIndex (0, 0);
        CXUnsavedFile file{"smoke.hpp", code, (unsigned long)std::strlen (code)};
        const char* args[] = {"-x", "c++", "-std=c++20"};
        CXTranslationUnit tu = nullptr;
        CXErrorCode err = clang_parseTranslationUnit2 (index, "smoke.hpp", args, 3, &file, 1,
                                                       CXTranslationUnit_None, &tu);
        REQUIRE (err == CXError_Success);
        REQUIRE (tu != nullptr);

        *errors = 0;
        for (unsigned i = 0, n = clang_getNumDiagnostics (tu); i < n; ++i)
        {
            CXDiagnostic d = clang_getDiagnostic (tu, i);
            if (clang_getDiagnosticSeverity (d) >= CXDiagnostic_Error)
            {
                ++*errors;
            }
            clang_disposeDiagnostic (d);
        }

        clang_visitChildren (
            clang_getTranslationUnitCursor (tu),
            [] (CXCursor c, CXCursor, CXClientData data)
            {
                if (c.kind == CXCursor_CXXMethod)
                {
                    ((Found*)data)
                        ->methods.push_back (cookcc::toString (clang_getCursorSpelling (c)));
                }
                return CXChildVisit_Recurse;
            },
            &found);

        CXFile f = clang_getFile (tu, "smoke.hpp");
        CXSourceRange range =
            clang_getRange (clang_getLocationForOffset (tu, f, 0),
                            clang_getLocationForOffset (tu, f, (unsigned)std::strlen (code)));
        CXToken* toks = nullptr;
        clang_tokenize (tu, range, &toks, &found.tokens);
        clang_disposeTokens (tu, toks, found.tokens);

        clang_disposeTranslationUnit (tu);
        clang_disposeIndex (index);
        return found;
    }
}

TEST_CASE ("libclang parses a class and tokenizes its tags")
{
    unsigned errors = 0;
    Found found = parse ("class Calc\n"
                         "{\n"
                         "    [[cookcc::lex (R\"([0-9]+)\")]]\n"
                         "    int parseInt ();\n"
                         "};\n",
                         &errors);
    CHECK (errors == 0);
    REQUIRE (found.methods.size () == 1);
    CHECK (found.methods[0] == "parseInt");
    // class Calc { [ [ cookcc :: lex ( R"([0-9]+)" ) ] ] int parseInt ( ) ; } ;
    CHECK (found.tokens == 20);
}

TEST_CASE ("libclang reports a syntax error")
{
    unsigned errors = 0;
    Found found = parse ("class Calc { int f ( };\n", &errors);
    CHECK (errors > 0);
}
