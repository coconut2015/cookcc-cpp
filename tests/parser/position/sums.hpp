// CookCC tests/javaap/position/Sums.java: the positions of the symbols of a rule, and an input with
// a name.
#include "sums_parser.hpp"

#include <fstream>
#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = SumsParser, output = "sums_parser.hpp", position = true)]]
Sums : public SumsParser<Sums>
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        NUMBER,
        PLUS [[cookcc::left]]
    };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number () { return std::stol (std::string (yyText ())); }

    [[cookcc::lex (R"("+")", token = PLUS)]]
    void plus () {}

    [[cookcc::lex (R"([ \n]+)")]]
    void space () {}

    [[cookcc::lex (".")]]
    void other ()
    {
        std::cout << yyLine () << ":" << yyColumn () << " ignore " << yyText () << "\n";
    }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (start, "sum", args = 1)]]
    void start (long sum)
    {
        std::cout << "sum " << sum << " to " << yyGetEndLine (1) << ":" << yyGetEndColumn (1)
                  << "\n";
    }

    [[cookcc::rule (sum, "NUMBER", args = 1)]]
    long first (long number) { return number; }

    [[cookcc::rule (sum, "sum PLUS sum", args = (1, 3))]]
    long add (long a, long b)
    {
        std::cout << yyGetInputName (0) << ":" << yyGetLine (0) << ":" << yyGetColumn (0) << " to "
                  << yyGetEndLine (0) << ":" << yyGetEndColumn (0) << " + at " << yyGetLine (2)
                  << ":" << yyGetColumn (2) << " offset " << yyGetOffset (2) << " to "
                  << yyGetEndOffset (2) << "\n";
        return a + b;
    }

    bool yyParseError (int token)
    {
        std::cout << yyGetErrorMessage (token) << "\n";
        return true;
    }

    static int testMain (int, char** argv)
    {
        std::ifstream in (argv[1], std::ios::binary);
        Sums parser;
        parser.yySetInput (in, argv[1]);
        return parser.yyParse () == 1 ? 0 : 2;
    }
};
