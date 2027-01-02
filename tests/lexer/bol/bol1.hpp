// CookCC tests/java/lexer/bol/bol1.xcc: ^ at the beginning of a line.

#include "bol1_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = Bol1Lexer, output = "bol1_lexer.hpp")]]
Bol1 : public Bol1Lexer<Bol1>
{
public:
    [[cookcc::lex ("^abc")]]
    void bol () { std::cout << "*" << yyText () << " " << std::boolalpha << yyIsBOL () << "*\n"; }

    [[cookcc::lex ("abc")]]
    [[cookcc::lex (R"(.|\n)")]]
    void other () { std::cout << "*" << yyText () << "*\n"; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
