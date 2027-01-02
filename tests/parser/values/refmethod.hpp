// Actions with the qualifiers & and const &, and noexcept. Not from CookCC: refmethod.output was
// checked by hand.

#include "refmethod_parser.hpp"

#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = RefMethodParser, output = "refmethod_parser.hpp", start = all)]]
RefMethod : public RefMethodParser<RefMethod>
{
public:
    enum class [[cookcc::tokens]]
    Token { NUMBER };

    [[cookcc::lex ("[0-9]", token = NUMBER)]]
    int number () & { return yyText ()[0] - '0'; }

    [[cookcc::lex ("[-+]")]]
    int sign () const & { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (all, "sum")]]
    void all (long value) & { std::cout << value << "\n"; }

    [[cookcc::rule (sum, "NUMBER")]]
    long first (int value) & { return value; }

    [[cookcc::rule (sum, "sum '+' NUMBER", args = (1, 3))]]
    long add (long a, int b) const & { return a + b; }

    [[cookcc::rule (sum, "sum '-' NUMBER", args = (1, 3))]]
    long subtract (long a, int b) const & noexcept { return a - b; }

    static int testMain (int, char**)
    {
        RefMethod parser;
        parser.yySetInput (std::string_view ("7+5-3"));
        return parser.yyParse ();
    }
};
