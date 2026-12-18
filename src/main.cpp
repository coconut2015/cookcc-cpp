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
#include "version.hpp"

#include <cstdio>
#include <string_view>

namespace
{
    const char* const USAGE =
        "Usage: cookcc-cpp [options] <grammar header>\n"
        "\n"
        "Reads a C++ class whose members carry [[cookcc::...]] tags, runs CookCC to compute\n"
        "the lexer and parser tables, and writes a header-only lexer and parser.\n"
        "\n"
        "Options:\n"
        "  --help       Print this help message.\n"
        "  --version    Print the version of cookcc-cpp and of the libclang it uses.\n";

    void
    printVersion ()
    {
        std::printf ("cookcc-cpp %s\n", cookcc::VERSION);
        std::printf ("libclang: %s\n", cookcc::libclangVersion ().c_str ());
    }
}

int
main (int argc, char** argv)
{
    if (argc < 2)
    {
        std::fputs (USAGE, stderr);
        return 2;
    }
    for (int i = 1; i < argc; ++i)
    {
        std::string_view arg = argv[i];
        if (arg == "--help" || arg == "-h")
        {
            std::fputs (USAGE, stdout);
            return 0;
        }
        if (arg == "--version")
        {
            printVersion ();
            return 0;
        }
        if (arg.size () > 1 && arg[0] == '-')
        {
            std::fprintf (stderr, "cookcc-cpp: error: unknown option '%s'\n", argv[i]);
            std::fputs ("Run 'cookcc-cpp --help' for the options.\n", stderr);
            return 2;
        }
    }
    std::fputs ("cookcc-cpp: error: reading grammars is not implemented yet\n", stderr);
    return 1;
}
