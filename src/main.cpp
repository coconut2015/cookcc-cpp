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
#include "model/diagnostics.hpp"
#include "model/grammar.hpp"
#include "reader/libclang.hpp"
#include "reader/reader.hpp"
#include "version.hpp"

#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    const char* const USAGE =
        "Usage: cookcc-cpp [options] <grammar header> [compiler flags] [-- compiler flags]\n"
        "\n"
        "Reads a C++ class whose members carry [[cookcc::...]] tags, runs CookCC to compute\n"
        "the lexer and parser tables, and writes a header-only lexer and parser.\n"
        "\n"
        "Options:\n"
        "  --help         Print this help message.\n"
        "  --version      Print the version of cookcc-cpp and of the libclang it uses.\n"
        "  --dump-model   Print the grammar read from the header, and stop.\n"
        "\n"
        "Compiler flags, used to parse the header: -I<dir>, -D<macro>[=value], -U<macro>,\n"
        "-std=<standard>, -isystem <dir>, -iquote <dir>, -include <file>. Anything after\n"
        "'--' is passed to the compiler as is. The default standard is C++17.\n";

    void
    printVersion ()
    {
        std::printf ("cookcc-cpp %s\n", cookcc::VERSION);
        std::printf ("libclang: %s\n", cookcc::libclangVersion ().c_str ());
    }

    int
    usageError (const std::string& message)
    {
        std::fprintf (stderr, "cookcc-cpp: error: %s\n", message.c_str ());
        std::fputs ("Run 'cookcc-cpp --help' for the options.\n", stderr);
        return 2;
    }

    bool
    startsWith (std::string_view s, std::string_view prefix)
    {
        return s.substr (0, prefix.size ()) == prefix;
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

    std::string header;
    std::vector<std::string> clangArgs;
    bool dumpModel = false;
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
        if (arg == "--dump-model")
        {
            dumpModel = true;
        }
        else if (arg == "--")
        {
            for (++i; i < argc; ++i)
            {
                clangArgs.push_back (argv[i]);
            }
        }
        else if (arg == "-I" || arg == "-D" || arg == "-U" || arg == "-isystem" ||
                 arg == "-iquote" || arg == "-include")
        {
            if (i + 1 >= argc)
            {
                return usageError ("missing value after '" + std::string (arg) + "'");
            }
            clangArgs.push_back (argv[i]);
            clangArgs.push_back (argv[++i]);
        }
        else if (startsWith (arg, "-I") || startsWith (arg, "-D") || startsWith (arg, "-U") ||
                 startsWith (arg, "-std="))
        {
            clangArgs.push_back (argv[i]);
        }
        else if (arg.size () > 1 && arg[0] == '-')
        {
            return usageError ("unknown option '" + std::string (arg) + "'");
        }
        else if (!header.empty ())
        {
            return usageError ("more than one grammar header: '" + header + "' and '" +
                               std::string (arg) + "'");
        }
        else
        {
            header = arg;
        }
    }
    if (header.empty ())
    {
        return usageError ("no grammar header");
    }

    std::string versionError = cookcc::checkLibclangVersion (cookcc::libclangVersion ());
    if (!versionError.empty ())
    {
        std::fprintf (stderr, "cookcc-cpp: error: %s\n", versionError.c_str ());
        return 1;
    }

    cookcc::Diagnostics diags;
    cookcc::model::Grammar grammar;
    bool ok = cookcc::reader::readGrammar (header, clangArgs, grammar, diags);
    diags.sort ();
    diags.print (stderr);
    if (!ok)
    {
        std::fprintf (stderr, "%u error%s.\n", diags.errorCount (),
                      diags.errorCount () == 1 ? "" : "s");
        return 1;
    }
    if (dumpModel)
    {
        std::fputs (cookcc::model::dump (grammar).c_str (), stdout);
        return 0;
    }
    std::fputs ("cookcc-cpp: error: generating code is not implemented yet; use --dump-model\n",
                stderr);
    return 1;
}
