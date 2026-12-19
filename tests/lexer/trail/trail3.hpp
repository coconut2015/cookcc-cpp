// CookCC tests/java/lexer/trail/trail3.xcc: trailing context.

#include "trail3_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = Trail3Lexer, output = "trail3_lexer.hpp")]]
    Trail3 : public Trail3Lexer<Trail3>
{
public:
    [[cookcc::lex ("a.*c/d")]]
    void trail () { std::cout << "-" << yyText () << "-\n"; }

    [[cookcc::lex ("abc")]]
    [[cookcc::lex (".|\\n")]]
    void other () { std::cout << "*" << yyText () << "*\n"; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
