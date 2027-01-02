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
#include "output/include.hpp"
#include "reader/libclang.hpp"
#include "reader/reader.hpp"
#include "version.hpp"
#include "xcc/writer.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#include <vector>

namespace
{
    const char* const USAGE =
        "Usage: cookcc-cpp [options] <grammar file> [compiler flags]\n"
        "                  [-- compiler flags]\n"
        "\n"
        "Reads a C++ class whose members carry [[cookcc::...]] tags, runs CookCC to compute\n"
        "the lexer and parser tables, and writes a header-only lexer and parser.\n"
        "\n"
        "The class names its generated base class and the header to write, relative to the\n"
        "grammar file, and derives from Name<Class>:\n"
        "  [[cookcc::option (base = Name, output = \"<file>\")]]\n"
        "If the grammar file does not include the header, an #include is added to it.\n"
        "\n"
        "Options:\n"
        "  -o <file>      Write the header to this file instead.\n"
        "  --lexer-table <full|ecs|compressed>\n"
        "                 Use this lexer table format instead of the grammar's.\n"
        "  --parser-table <ecs|compressed>\n"
        "                 Use this parser table format instead of the grammar's.\n"
        "  --long-tokens, --no-long-tokens\n"
        "                 Make the lexer faster for long tokens, or not, instead of the grammar's\n"
        "                 long_tokens.\n"
        "  --keep-grammar Never change the grammar file: it is an error if it does not include\n"
        "                 the output. For builds.\n"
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
        "'--' is passed to the compiler as is. The default standard is C++17.\n"
        "\n"
        "@<file> stands for the arguments in a file, one on each line. It has to come before\n"
        "'--'.\n";

    // Prints what an option asks for, and returns the exit code.
    int
    printResult (const std::string& text)
    {
        // what is written is only known after the flush
        if (std::fputs (text.c_str (), stdout) < 0 || std::fflush (stdout) != 0)
        {
            std::fprintf (stderr, "cookcc-cpp: error: cannot write to the standard output: %s\n",
                          std::strerror (errno));
            return 1;
        }
        return 0;
    }

    int
    printVersion ()
    {
        return printResult (std::string ("cookcc-cpp ") + cookcc::VERSION +
                            "\nlibclang: " + cookcc::libclangVersion () + "\n");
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
        std::error_code ec;
        // a directory can be opened on some systems, but not read
        if (!in || std::filesystem::is_directory (name, ec))
        {
            return false;
        }
        text.clear ();
        char buffer[16384];
        while (in.read (buffer, sizeof (buffer)) || in.gcount () > 0)
        {
            text.append (buffer, static_cast<std::size_t> (in.gcount ()));
        }
        return !in.bad ();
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
    // changes. Refuses to replace a file cookcc-cpp did not write, or that it cannot read.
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
        else if (std::error_code ec; std::filesystem::exists (name, ec))
        {
            return "cannot read '" + name + "', which exists; it is not replaced";
        }
        return writeFile (name, text) ? "" : "cannot write '" + name + "'";
    }

    // Writes text over the file through a temporary file, keeping the file's permissions.
    std::string
    replaceFile (const std::string& name, const std::string& text)
    {
        namespace fs = std::filesystem;
#ifdef _WIN32
        const bool writable = ::_access (name.c_str (), 2) == 0;
#else
        const bool writable = ::access (name.c_str (), W_OK) == 0;
#endif
        if (!writable)
        {
            return std::strerror (errno);
        }
        std::string temp = name + ".cookcc-tmp";
        if (!writeFile (temp, text))
        {
            std::error_code ec;
            fs::remove (temp, ec);
            return "cannot write '" + temp + "'";
        }
        std::error_code ec;
        fs::permissions (temp, fs::status (name).permissions (), ec);
        fs::rename (temp, name, ec);
        if (ec)
        {
            fs::remove (temp, ec);
            return ec.message ();
        }
        return "";
    }

    // The directories where the compiler looks for an #include, as the flags write them.
    std::vector<std::string>
    includeDirs (const std::vector<std::string>& clangArgs)
    {
        std::vector<std::string> dirs;
        for (std::size_t i = 0; i < clangArgs.size (); ++i)
        {
            const std::string& arg = clangArgs[i];
            if (arg == "-I" || arg == "-isystem" || arg == "-iquote")
            {
                if (i + 1 < clangArgs.size ())
                {
                    dirs.push_back (clangArgs[++i]);
                }
            }
            else if (arg.compare (0, 2, "-I") == 0)
            {
                dirs.push_back (arg.substr (2));
            }
        }
        return dirs;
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

    // the arguments of an @file take its place
    std::vector<std::string> expanded;
    bool options = true;
    for (int i = 0; i < argc; ++i)
    {
        std::string arg = argv[i];
        options = options && arg != "--";
        if (i == 0 || !options || arg[0] != '@')
        {
            expanded.push_back (arg);
            continue;
        }
        std::ifstream file (arg.substr (1));
        if (!file)
        {
            return usageError ("cannot read '" + arg.substr (1) + "'");
        }
        std::string line;
        while (std::getline (file, line))
        {
            if (!line.empty () && line.back () == '\r')
            {
                line.pop_back ();
            }
            if (!line.empty ())
            {
                expanded.push_back (line);
            }
        }
    }
    std::vector<char*> pointers;
    for (std::string& arg : expanded)
    {
        pointers.push_back (arg.data ());
    }
    argc = static_cast<int> (pointers.size ());
    argv = pointers.data ();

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
    std::optional<bool> longTokens;
    std::string parserTable;
    bool keepGrammar = false;
    for (int i = 1; i < argc; ++i)
    {
        std::string_view arg = argv[i];
        if (arg == "--help" || arg == "-h")
        {
            return printResult (USAGE);
        }
        if (arg == "--version")
        {
            return printVersion ();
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
        else if (arg == "--parser-table")
        {
            if (i + 1 >= argc)
            {
                return usageError ("missing table format after '--parser-table'");
            }
            parserTable = argv[++i];
            if (parserTable != "ecs" && parserTable != "compressed")
            {
                return usageError ("the parser table format is ecs or compressed, not '" +
                                   parserTable + "'");
            }
        }
        else if (arg == "--long-tokens" || arg == "--no-long-tokens")
        {
            longTokens = arg == "--long-tokens";
        }
        else if (arg == "--keep-grammar")
        {
            keepGrammar = true;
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
#ifdef _WIN32
    // clang joins the names of directories and files with '/'
    std::replace (header.begin (), header.end (), '\\', '/');
#endif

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

    std::string source;
    if (!readFile (header, source))
    {
        std::fprintf (stderr, "cookcc-cpp: error: cannot read '%s'\n", header.c_str ());
        return 1;
    }

    // The output is relative to the grammar file; -o replaces it. The grammar file includes it,
    // but it may not exist yet, and an old one may not match the grammar: the parse gets a
    // stand-in in memory, and -include of it when the grammar file does not include it yet.
    namespace fs = std::filesystem;
    cookcc::reader::EarlyOptions early = cookcc::reader::findEarlyOptions (header, clangArgs);
    fs::path headerDir = fs::absolute (fs::path (header)).lexically_normal ().parent_path ();
    fs::path outPath;
    if (!output.empty ())
    {
        outPath = fs::absolute (fs::path (output)).lexically_normal ();
    }
    else if (!early.output.empty ())
    {
        outPath = (headerDir / fs::path (early.output)).lexically_normal ();
    }
    if (dump == Dump::None && early.output.empty ())
    {
        std::fprintf (stderr,
                      "cookcc-cpp: error: no output file: name it with [[cookcc::option (output "
                      "= \"<file>\")]] on the grammar class, relative to its file\n");
        return 1;
    }
    std::vector<cookcc::output::Include> includes;
    if (!outPath.empty ())
    {
        includes = cookcc::output::findIncludes (source, outPath.filename ().string ());
    }
    const bool included = !includes.empty ();
    bool found = false;
    std::vector<std::pair<std::string, std::string>> unsaved;
    std::error_code ec;
    const bool outExists = !outPath.empty () && fs::exists (outPath, ec);
    if (!outPath.empty () && (!early.base.empty () || !outExists))
    {
        // clang names an included file after the includer: give it both names. Without a base
        // there is nothing to stand in for, but an empty file lets the parse go on, so that the
        // error says what is missing.
        std::string stub =
            early.base.empty () ? std::string () : cookcc::codegen::writeStub (early.base);
        unsaved.emplace_back (outPath.generic_string (), stub);
        fs::path headerParent = fs::path (header).parent_path ();
        fs::path relative = (headerParent.empty () ? fs::path (".") : headerParent) /
                            outPath.lexically_relative (headerDir);
        if (relative.lexically_normal () != outPath)
        {
            unsaved.emplace_back (relative.generic_string (), stub);
        }
        // and the names it has through the include directories
        std::vector<std::string> dirs = includeDirs (clangArgs);
        dirs.insert (dirs.begin (), headerParent.empty () ? "." : headerParent.generic_string ());
        for (const cookcc::output::Include& include : includes)
        {
            for (const std::string& dir : dirs)
            {
                std::string name = dir + "/" + include.path;
                fs::path path = fs::absolute (fs::path (name)).lexically_normal ();
                if (cookcc::output::sameName (path.generic_string (), outPath.generic_string ()))
                {
                    found = true;
                    unsaved.emplace_back (name, stub);
#ifdef _WIN32
                    // the name that clang makes for a directory of -I
                    unsaved.emplace_back (dir + "\\" + include.path, stub);
#endif
                }
            }
        }
        if (!included)
        {
            clangArgs.push_back ("-include");
            clangArgs.push_back (outPath.generic_string ());
        }
    }

    cookcc::model::Grammar grammar;
    if (!cookcc::reader::readGrammar (header, clangArgs, grammar, diags, unsaved))
    {
        if (included && early.base.empty () && !outExists)
        {
            diags.note ({header, includes[0].line, 1},
                        "this includes the output, which is not written yet; the tool stands in "
                        "for it only when the grammar class names its base class: "
                        "[[cookcc::option (base = Name)]]");
        }
        else if (included && !found && !outExists)
        {
            diags.note ({header, includes[0].line, 1},
                        "this includes the output, '" + outPath.generic_string () +
                            "', but no include directory leads there: add one with -I, or "
                            "change the #include");
        }
        return fail ();
    }
    if (dump == Dump::None && output.empty () &&
        (headerDir / fs::path (grammar.options.output.text)).lexically_normal () != outPath)
    {
        // it was looked for before the #includes were read, which can decide an #if
        diags.error (grammar.options.pos.file.empty () ? grammar.pos : grammar.options.pos,
                     "the output of the grammar class is '" + grammar.options.output.text +
                         "', but '" + early.output +
                         "' was found first in the file; remove any other "
                         "[[cookcc::option]], or name the output with -o");
        return fail ();
    }
    if (dump == Dump::None && !included && keepGrammar)
    {
        diags.error ({header, grammar.topLevelPos.line, 1},
                     "the grammar does not include its output; add #include \"" +
                         outPath.filename ().string () + "\" above this line");
        return fail ();
    }

    // an output written for another class is not replaced: grammar classes get copied
    std::string sourceName = fs::absolute (fs::path (header))
                                 .lexically_normal ()
                                 .lexically_relative (outPath.parent_path ())
                                 .generic_string ();
    std::string outName = outPath.empty () ? "" : outPath.filename ().string ();
    std::string old;
    if (dump == Dump::None && readFile (outPath.string (), old))
    {
        if (old.find ("\n// cookcc-cpp base: ") == std::string::npos)
        {
            diags.error (grammar.pos, "'" + outPath.string () +
                                          "' exists and was not written by cookcc-cpp; it is "
                                          "not replaced");
            return fail ();
        }
        std::string oldClass = cookcc::output::markerValue (old, cookcc::codegen::CLASS_MARKER);
        std::string oldSource = cookcc::output::markerValue (old, cookcc::codegen::SOURCE_MARKER);
        if (!oldClass.empty () && oldClass != grammar.qualifiedName)
        {
            diags.error (grammar.pos, "'" + outName + "' was generated for class '" + oldClass +
                                          "' from " + oldSource +
                                          "; two grammar classes cannot share one output");
            return fail ();
        }
        if (!oldSource.empty () && oldSource != sourceName)
        {
            diags.warning (grammar.pos, "'" + outName + "' was generated from " + oldSource +
                                            ", now from " + sourceName);
        }
    }
    if (!lexerTable.empty ())
    {
        grammar.options.lexerTable = lexerTable;
    }
    if (!parserTable.empty ())
    {
        grammar.options.parserTable = parserTable;
    }
    if (longTokens)
    {
        grammar.options.longTokens = *longTokens;
    }
    if (dump == Dump::Model)
    {
        diags.print (stderr);
        return printResult (cookcc::model::dump (grammar));
    }

    cookcc::xcc::XccDocument xcc;
    if (!cookcc::xcc::writeXcc (grammar, xcc, diags))
    {
        return fail ();
    }
    if (dump == Dump::Xcc)
    {
        diags.print (stderr);
        return printResult (xcc.text);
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
        return printResult (cookcc::mapping::dump (xtx, grammar, xcc));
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
    // the #include is added last, so that the lines of the messages still match the grammar
    // file; the header counts it already
    std::string includePath = outPath.lexically_relative (headerDir).generic_string ();
    cookcc::output::AddedInclude added;
    if (!included)
    {
        added = cookcc::output::addInclude (source, includePath, grammar.topLevelPos.line);
    }
    std::string text =
        cookcc::codegen::writeHeader (grammar, xtx, xcc, sourceName, diags, added.line);
    if (text.empty ())
    {
        return fail ();
    }
    error = updateFile (outPath.string (), text);
    if (!error.empty ())
    {
        std::fprintf (stderr, "cookcc-cpp: error: %s\n", error.c_str ());
        return 1;
    }

    if (!included)
    {
        const std::string& path = includePath;
        cookcc::SourcePos pos{header, added.line, 1};
        error = replaceFile (header, added.text);
        if (!error.empty ())
        {
            diags.error (pos, "cannot add #include \"" + path + "\" here: " + error +
                                  "; add it yourself");
            return fail ();
        }
        diags.note (pos, "added #include \"" + path + "\"");
        diags.print (stderr);
    }
    return 0;
}
