// CookCC's ParserPositionTest: a list of declarations such as "public static x = (1 + 2) * y;".
// Each rule records the position of its symbols and of the whole rule. The value of each symbol is
// its text without white space, to compare it with the input at the position.
#include "symbols_parser.hpp"

#include <iostream>
#include <random>
#include <string>
#include <string_view>
#include <vector>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = SymbolsParser, output = "symbols_parser.hpp", start = program,
                        position = true)]]
Symbols : public SymbolsParser<Symbols>
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        PUBLIC,
        STATIC,
        NAME,
        PLUS [[cookcc::left]],
        TIMES [[cookcc::left]]
    };

    [[cookcc::lex ("public", token = PUBLIC)]]
    [[cookcc::lex ("static", token = STATIC)]]
    [[cookcc::lex ("[a-z0-9]+", token = NAME)]]
    [[cookcc::lex (R"("+")", token = PLUS)]]
    [[cookcc::lex (R"("*")", token = TIMES)]]
    [[cookcc::lex ("[=]", token = '=')]]
    [[cookcc::lex ("[;]", token = ';')]]
    [[cookcc::lex ("[(]", token = '(')]]
    [[cookcc::lex ("[)]", token = ')')]]
    std::string text () { return std::string (yyText ()); }

    [[cookcc::lex (R"([ \t\n]+)")]]
    void space () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "")]]
    std::string noProgram () { return rule ("program", {}); }

    [[cookcc::rule (program, "program decl", args = (1, 2))]]
    std::string program (std::string a, std::string b) { return rule ("program", {a, b}); }

    [[cookcc::rule (decl, "public static NAME '=' expr ';'", args = (1, 2, 3, 4, 5, 6))]]
    std::string decl (std::string a, std::string b, std::string c, std::string d, std::string e,
                      std::string f)
    {
        return rule ("decl", {a, b, c, d, e, f});
    }

    [[cookcc::rule (decl, "error ';'", args = 2)]]
    std::string error (std::string semicolon)
    {
        rule ("error", {"?", semicolon});
        return "?";
    }

    [[cookcc::rule (public, "")]]
    std::string noPublic () { return rule ("public", {}); }

    [[cookcc::rule (public, "PUBLIC", args = 1)]]
    std::string isPublic (std::string a) { return rule ("public", {a}); }

    [[cookcc::rule (static, "")]]
    std::string noStatic () { return rule ("static", {}); }

    [[cookcc::rule (static, "STATIC", args = 1)]]
    std::string isStatic (std::string a) { return rule ("static", {a}); }

    [[cookcc::rule (expr, "NAME", args = 1)]]
    std::string name (std::string a) { return rule ("expr", {a}); }

    [[cookcc::rule (expr, "expr PLUS expr", args = (1, 2, 3))]]
    [[cookcc::rule (expr, "expr TIMES expr", args = (1, 2, 3))]]
    [[cookcc::rule (expr, "'(' expr ')'", args = (1, 2, 3))]]
    std::string expr (std::string a, std::string b, std::string c)
    {
        return rule ("expr", {a, b, c});
    }

    bool yyParseError (int token)
    {
        errors.push_back (yyGetErrorMessage (token));
        return yyIsUnhandledTerminal (token);
    }

    static int testMain (int, char**)
    {
        std::cout << "symbols\n";
        const std::string symbols = "x = 1;\n\n  static y =\n 2 + 3;\n";
        Symbols parser;
        parser.yySetInput (std::string_view (symbols));
        std::cout << "  returned " << parser.yyParse () << "\n";
        // "public" is missing: an empty spot after the symbol before it
        parser.print ({"decl", "expr", "decl 1", "decl 2"});
        parser.check (symbols);

        std::cout << "errors\n";
        Symbols bad;
        bad.yySetInput (std::string_view ("a = 1;\n b = 2\n + ) c;\nd = ;e = 3;"));
        std::cout << "  returned " << bad.yyParse () << "\n";
        // what the parser had read of the rule and what it skipped, up to the ";"
        bad.print ({"error 1", "error", "decl"});

        std::cout << "error at the start\n";
        Symbols start;
        start.yySetInput (std::string_view ("\n ;"));
        std::cout << "  returned " << start.yyParse () << "\n";
        start.print ({"error 1", "error"});

        std::cout << "input name\n";
        Symbols named;
        named.yySetInput (std::string_view ("a = 1; b"), "test.txt");
        std::cout << "  returned " << named.yyParse () << "\n";
        named.print ({});
        for (const Record& record : named.records)
        {
            if (record.name != "test.txt")
            {
                std::cout << "FAILED: the name is '" << record.name << "'\n";
            }
        }

        std::cout << "random\n";
        std::mt19937 random (97);
        std::size_t records = 0;
        for (int i = 0; i < 2000; ++i)
        {
            std::string input;
            for (std::size_t n = random () % 4; n > 0; --n)
            {
                input += random () % 2 == 0 ? space (random) : "";
                input += random () % 2 == 0 ? "public" + space (random) : "";
                input += random () % 2 == 0 ? "static" + space (random) : "";
                input += "x" + space (random) + "=" + expr (random, 3) + space (random) + ";";
            }
            Symbols p;
            p.yySetInput (std::string_view (input));
            if (p.yyParse () != 0)
            {
                std::cout << "FAILED: does not parse: " << input << "\n";
            }
            p.check (input);
            records += p.records.size ();
        }
        if (records < 10000)
        {
            std::cout << "FAILED: too few symbols\n";
        }
        return 0;
    }

private:
    /** A symbol of a rule, or a rule. */
    struct Record
    {
        std::string name;
        std::size_t line;
        std::size_t column;
        std::size_t offset;
        std::size_t endLine;
        std::size_t endColumn;
        std::size_t endOffset;
        std::string rule;
        std::string text;
    };

    std::string rule (const std::string& name, const std::vector<std::string>& values)
    {
        std::string text;
        for (std::size_t i = 0; i < values.size (); ++i)
        {
            add (static_cast<int> (i) + 1, name + " " + std::to_string (i + 1), values[i]);
            text += values[i];
        }
        add (0, name, text);
        return text;
    }

    void add (int i, const std::string& name, const std::string& text)
    {
        records.push_back ({yyGetInputName (i), yyGetLine (i), yyGetColumn (i), yyGetOffset (i),
                            yyGetEndLine (i), yyGetEndColumn (i), yyGetEndOffset (i), name, text});
    }

    void print (const std::vector<std::string>& rules) const
    {
        for (const std::string& error : errors)
        {
            std::cout << "  " << error << "\n";
        }
        for (const std::string& name : rules)
        {
            std::cout << "  " << name << ":";
            for (const Record& r : records)
            {
                if (r.rule == name)
                {
                    std::cout << " " << r.line << ":" << r.column << "@" << r.offset << "-"
                              << r.endLine << ":" << r.endColumn << "@" << r.endOffset;
                }
            }
            std::cout << "\n";
        }
    }

    /** The line and column of a char, by counting from the start of the input. */
    static std::string count (const std::string& text, std::size_t offset)
    {
        std::size_t line = 1;
        std::size_t column = 1;
        for (std::size_t i = 0; i < offset; ++i)
        {
            ++column;
            if (text[i] == '\n')
            {
                ++line;
                column = 1;
            }
        }
        return std::to_string (line) + ":" + std::to_string (column);
    }

    /** Checks that the position of each symbol is that of its text in the input. */
    void check (const std::string& input) const
    {
        static const std::string white = " \t\n";
        for (const Record& r : records)
        {
            std::string text;
            for (std::size_t i = r.offset; i < r.endOffset; ++i)
            {
                if (white.find (input[i]) == std::string::npos)
                {
                    text += input[i];
                }
            }
            bool ok = count (input, r.offset) ==
                          std::to_string (r.line) + ":" + std::to_string (r.column) &&
                      count (input, r.endOffset) ==
                          std::to_string (r.endLine) + ":" + std::to_string (r.endColumn) &&
                      text == r.text;
            if (r.offset < r.endOffset)
            {
                // no white space before or after it
                ok = ok && white.find (input[r.offset]) == std::string::npos &&
                     white.find (input[r.endOffset - 1]) == std::string::npos;
            }
            else if (r.offset > 0)
            {
                // an empty symbol is right after the one before it
                ok = ok && white.find (input[r.offset - 1]) == std::string::npos;
            }
            if (!ok)
            {
                std::cout << "FAILED: " << r.rule << " '" << r.text << "' at " << r.offset << " in "
                          << input << "\n";
            }
        }
    }

    static std::string space (std::mt19937& random)
    {
        static const char* const spaces[] = {" ", "\n", "\n\n ", "\t"};
        return spaces[random () % 4];
    }

    static std::string expr (std::mt19937& random, int depth)
    {
        static const char* const names[] = {"a", "bc", "12"};
        std::size_t type = depth == 0 ? 0 : random () % 4;
        if (type == 0)
        {
            return names[random () % 3];
        }
        std::string text = type == 1 ? "(" + space (random) : "";
        text += expr (random, depth - 1);
        text += space (random);
        if (type == 1)
        {
            return text + ")";
        }
        text += type == 2 ? "+" : "*";
        text += space (random);
        return text + expr (random, depth - 1);
    }

    std::vector<Record> records;
    std::vector<std::string> errors;
};
