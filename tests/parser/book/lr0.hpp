// CookCC's tests/java/parser/book/lr0: nested parentheses.

#include "lr0_parser.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = Lr0Parser, output = "lr0_parser.hpp",
                        start = S)]] Lr0 : public Lr0Parser<Lr0>
{
public:
    [[cookcc::lex ("[()]")]]
    int parenthesis () { return yyText ()[0]; }

    [[cookcc::lex (R"(.|\n)")]]
    void skip () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (S, "'(' S ')' S", args = (2, 4))]]
    std::string nested (const std::string& a, const std::string& b)
    {
        std::cout << "(" << a << ")" << b << "\n";
        return "(" + a + ")" + b;
    }

    [[cookcc::rule (S, "")]]
    std::string empty ()
    {
        std::cout << "e\n";
        return "e";
    }
};
