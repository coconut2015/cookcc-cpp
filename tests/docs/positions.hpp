// The example of docs_src/guide/positions.rst.
#include "positions_parser.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = PositionsParser, output = "positions_parser.hpp",
                        start = lines, position = true)]]
Positions : public PositionsParser<Positions>
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        NUMBER,
        DIVIDE [[cookcc::left]]
    };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number () { return std::stol (std::string (yyText ())); }

    [[cookcc::lex ("[/]", token = DIVIDE)]]
    void divide () {}

    [[cookcc::lex (R"(\n)")]]
    int line () { return '\n'; }

    [[cookcc::lex (R"([ \t\r]+)")]]
    void space () {}

    // [other]
    [[cookcc::lex (".")]]
    void other ()
    {
        std::cout << yyLine () << ":" << yyColumn () << ": ignored " << yyText () << "\n";
    }
    // [other end]

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void end () {}

    [[cookcc::rule (lines, "")]]
    [[cookcc::rule (lines, R"(lines error '\n')")]]
    void lines () {}

    [[cookcc::rule (lines, R"(lines expr '\n')", args = 2)]]
    void result (long value) { std::cout << value << "\n"; }

    [[cookcc::rule (expr, "NUMBER", args = 1)]]
    long value (long number) { return number; }

    // [rule]
    [[cookcc::rule (expr, "expr DIVIDE expr", args = (1, 3))]]
    long quotient (long a, long b)
    {
        if (b == 0)
        {
            std::cout << yyGetLine (2) << ":" << yyGetColumn (2) << ": division by zero\n";
            return 0;
        }
        return a / b;
    }
    // [rule end]
};
