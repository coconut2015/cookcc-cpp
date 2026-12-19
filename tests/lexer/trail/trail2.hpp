// CookCC tests/java/lexer/trail/trail2.xcc: trailing context.

#include "trail2_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = Trail2Lexer, output = "trail2_lexer.hpp")]]
    Trail2 : public Trail2Lexer<Trail2>
{
public:
    [[cookcc::lex ("abc/d.*f")]]
    void trail () { std::cout << "-" << yyText () << "-\n"; }

    [[cookcc::lex ("abc")]]
    [[cookcc::lex (".|\\n")]]
    void other () { std::cout << "*" << yyText () << "*\n"; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
