// Actions of rules that return int: the value of the rule, or with value = false the result of
// yyParse (), which ends there. An int value of the start symbol is the result too. Not from
// CookCC: ints.output was worked out by hand.

#include "ints_parser.hpp"

#include <iostream>
#include <string>
#include <string_view>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = IntsParser, output = "ints_parser.hpp", start = program,
                        recovery = false)]]
Ints : public IntsParser<Ints>
{
public:
    enum class [[cookcc::tokens]]
    Token { NUMBER, QUIT, ADD [[cookcc::left]] };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    int number () { return std::stoi (std::string (yyText ())); }

    [[cookcc::lex ("quit", token = QUIT)]]
    [[cookcc::lex ("'+'", token = ADD)]]
    [[cookcc::lex ("' '+")]]
    void skip () {}

    [[cookcc::lex ("[();!?]")]]
    int punctuation () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "lines")]]
    int program (int sum) { return sum; }

    // the value of the start symbol is not an int: the result is 0
    [[cookcc::rule (program, "lines '!'", args = 1)]]
    long big (int sum) { return sum; }

    // no value
    [[cookcc::rule (program, "lines '?'", args = 1)]]
    void none (int) {}

    [[cookcc::rule (lines, "")]]
    int empty () { return 0; }

    [[cookcc::rule (lines, "lines expr ';'", args = (1, 2), value = true)]]
    int more (int sum, int value) { return sum + value; }

    [[cookcc::rule (lines, "lines QUIT ';'", args = 1, value = false)]]
    int quit (int sum) { return 100 + sum; }

    [[cookcc::rule (expr, "NUMBER")]]
    [[cookcc::rule (expr, "'(' expr ')'", args = 2)]]
    int same (int value) { return value; }

    [[cookcc::rule (expr, "expr ADD expr", args = (1, 3))]]
    int add (int a, int b) { return a + b; }

    static int testMain (int, char**)
    {
        for (const char* text : {"", "1+2; 4;", "(2+3)+1;", "5; !", "5; ?", "1; 2; quit; 4;",
                                 "1; 2; quit; )", "7; )"})
        {
            Ints parser;
            parser.yySetInput (std::string_view (text));
            std::cout << "'" << text << "': " << parser.yyParse () << "\n";
        }
        return 0;
    }
};
