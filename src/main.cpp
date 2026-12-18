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
#include "codegen/header.hpp"
#include "cookcc/mapping.hpp"
#include "cookcc/runner.hpp"
#include "cookcc/xtx.hpp"
#include "model/diagnostics.hpp"
#include "model/grammar.hpp"
#include "reader/libclang.hpp"
#include "reader/reader.hpp"
#include "version.hpp"
#include "xcc/writer.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    const char* const USAGE =
        "Usage: cookcc-cpp [options] -o <output> <grammar header> [compiler flags]\n"
        "                  [-- compiler flags]\n"
        "\n"
        "Reads a C++ class whose members carry [[cookcc::...]] tags, runs CookCC to compute\n"
        "the lexer and parser tables, and writes a header-only lexer and parser.\n"
        "\n"
        "Options:\n"
        "  -o <file>      The header to write. The grammar class names its base class\n"
        "                 with [[cookcc::option (base = Name)]], includes this file and\n"
        "                 derives from Name<Class>. If the file does not exist yet, a\n"
        "                 stand-in is written first, so that the class can be parsed.\n"
        "  --lexer-table <full|ecs|compressed>\n"
        "                 Use this lexer table format instead of the grammar's.\n"
        "  --help         Print this help message.\n"
        "  --version      Print the version of cookcc-cpp and of the libclang it uses.\n"
        "  --dump-model   Print the grammar read from the header, and stop.\n"
        "  --dump-xcc     Print the grammar as CookCC's .xcc input, and stop.\n"
        "  --dump-xtx     Run CookCC, print the tables it computed, and stop.\n"
        "  --cookcc-jar <file>\n"
        "                 The CookCC jar (1.0.0 or newer). Without it, the COOKCC_JAR\n"
        "                 environment variable. Java comes from JAVA_HOME, else the PATH.\n"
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
    readFile (const std::string& name, std::string& text)
    {
        std::ifstream in (name, std::ios::binary);
        if (!in)
        {
            return false;
        }
        std::ostringstream s;
        s << in.rdbuf ();
        text = s.str ();
        return true;
    }

    bool
    writeFile (const std::string& name, const std::string& text)
    {
        std::ofstream out (name, std::ios::binary);
        out << text;
        out.close ();
        return static_cast<bool> (out);
    }

    // Writes text unless the file already holds it, so that its time stamp moves only when it
    // changes. Refuses to replace a file cookcc-cpp did not write.
    std::string
    updateFile (const std::string& name, const std::string& text)
    {
        std::string old;
        if (readFile (name, old))
        {
            if (old == text)
            {
                return "";
            }
            if (old.find ("\n// cookcc-cpp base: ") == std::string::npos)
            {
                return "'" + name +
                       "' exists and was not written by cookcc-cpp; it is not replaced";
            }
        }
        return writeFile (name, text) ? "" : "cannot write '" + name + "'";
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
    enum class Dump
    {
        None,
        Model,
        Xcc,
        Xtx
    };
    Dump dump = Dump::None;
    std::string jarOption;
    std::string output;
    std::string lexerTable;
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
            dump = Dump::Model;
        }
        else if (arg == "--dump-xcc")
        {
            dump = Dump::Xcc;
        }
        else if (arg == "--dump-xtx")
        {
            dump = Dump::Xtx;
        }
        else if (arg == "--cookcc-jar")
        {
            if (i + 1 >= argc)
            {
                return usageError ("missing file after '--cookcc-jar'");
            }
            jarOption = argv[++i];
        }
        else if (arg == "--lexer-table")
        {
            if (i + 1 >= argc)
            {
                return usageError ("missing table format after '--lexer-table'");
            }
            lexerTable = argv[++i];
            if (lexerTable != "full" && lexerTable != "ecs" && lexerTable != "compressed")
            {
                return usageError ("the lexer table format is full, ecs or compressed, not '" +
                                   lexerTable + "'");
            }
        }
        else if (arg == "-o")
        {
            if (i + 1 >= argc)
            {
                return usageError ("missing file after '-o'");
            }
            output = argv[++i];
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
    if (dump == Dump::None && output.empty ())
    {
        return usageError ("no output file: give -o <file>");
    }

    std::string versionError = cookcc::checkLibclangVersion (cookcc::libclangVersion ());
    if (!versionError.empty ())
    {
        std::fprintf (stderr, "cookcc-cpp: error: %s\n", versionError.c_str ());
        return 1;
    }

    cookcc::Diagnostics diags;
    auto fail = [&diags] ()
    {
        diags.sort ();
        diags.print (stderr);
        std::fprintf (stderr, "%u error%s.\n", diags.errorCount (),
                      diags.errorCount () == 1 ? "" : "s");
        return 1;
    };

    if (dump == Dump::None)
    {
        // the grammar includes the output; without it, the class cannot be parsed
        std::string base = cookcc::reader::findBaseOption (header, clangArgs);
        std::string old;
        if (!base.empty () &&
            (!readFile (output, old) ||
             old.find (cookcc::codegen::baseMarker (base) + "\n") == std::string::npos))
        {
            std::string error = updateFile (output, cookcc::codegen::writeStub (base));
            if (!error.empty ())
            {
                std::fprintf (stderr, "cookcc-cpp: error: %s\n", error.c_str ());
                return 1;
            }
        }
    }

    cookcc::model::Grammar grammar;
    if (!cookcc::reader::readGrammar (header, clangArgs, grammar, diags))
    {
        return fail ();
    }
    if (!lexerTable.empty ())
    {
        grammar.options.lexerTable = lexerTable;
    }
    if (dump == Dump::Model)
    {
        diags.print (stderr);
        std::fputs (cookcc::model::dump (grammar).c_str (), stdout);
        return 0;
    }

    cookcc::xcc::XccDocument xcc;
    if (!cookcc::xcc::writeXcc (grammar, xcc, diags))
    {
        return fail ();
    }
    if (dump == Dump::Xcc)
    {
        diags.print (stderr);
        std::fputs (xcc.text.c_str (), stdout);
        return 0;
    }

    std::string jar;
    std::string error = cookcc::runner::findJar (jarOption, jar);
    std::string xtxText;
    if (error.empty ())
    {
        error = cookcc::runner::run (jar, xcc.text, xtxText);
    }
    cookcc::xtx::Document xtx;
    if (error.empty ())
    {
        error = cookcc::xtx::read (xtxText, xtx);
        if (!error.empty ())
        {
            error = "cannot read CookCC's XTX: " + error;
        }
    }
    if (!error.empty ())
    {
        std::fprintf (stderr, "cookcc-cpp: error: %s\n", error.c_str ());
        return 1;
    }
    cookcc::mapping::reportMessages (xtx, grammar, xcc, diags);
    if (diags.hasErrors () || !cookcc::mapping::checkIds (xtx, grammar, xcc, diags))
    {
        return fail ();
    }
    diags.sort ();
    diags.print (stderr);
    if (dump == Dump::Xtx)
    {
        std::fputs (cookcc::mapping::dump (xtx, grammar, xcc).c_str (), stdout);
        return 0;
    }
    // the messages so far are printed; collect the ones of writing the code apart
    diags = cookcc::Diagnostics ();
    if (grammar.options.base.empty ())
    {
        diags.error (grammar.options.pos.file.empty () ? grammar.pos : grammar.options.pos,
                     "the generated base class needs a name: [[cookcc::option (base = " +
                         grammar.className + "Base)]], and " + grammar.className +
                         " derives from " + grammar.className + "Base<" + grammar.className + ">");
        return fail ();
    }
    if (xtx.parser)
    {
        std::fputs ("cookcc-cpp: warning: the parser is not generated yet; only the lexer is\n",
                    stderr);
    }
    std::string text = cookcc::codegen::writeHeader (grammar, xtx, xcc, header, diags);
    if (text.empty ())
    {
        return fail ();
    }
    error = updateFile (output, text);
    if (!error.empty ())
    {
        std::fprintf (stderr, "cookcc-cpp: error: %s\n", error.c_str ());
        return 1;
    }
    return 0;
}
