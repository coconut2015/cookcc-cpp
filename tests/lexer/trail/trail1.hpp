// CookCC tests/java/lexer/trail/trail1.xcc: trailing context.

#include "trail1_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = Trail1Lexer, output = "trail1_lexer.hpp")]]
    Trail1 : public Trail1Lexer<Trail1>
{
public:
    [[cookcc::lex ("abc*/d")]]
    void trail () { std::cout << "-" << yyText () << "-\n"; }

    [[cookcc::lex ("abc")]]
    [[cookcc::lex (".|\\n")]]
    void other () { std::cout << "*" << yyText () << "*\n"; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
