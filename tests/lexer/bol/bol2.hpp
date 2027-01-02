// CookCC tests/java/lexer/bol/bol2.xcc: ^ in two lexer states.

#include "bol2_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = Bol2Lexer, output = "bol2_lexer.hpp")]]
Bol2 : public Bol2Lexer<Bol2>
{
public:
    [[cookcc::lex ("^abc")]]
    void bol ()
    {
        std::cout << "*" << yyText () << " " << std::boolalpha << yyIsBOL () << "*\n";
        yyBegin (TEST);
    }

    [[cookcc::lex ("abc")]]
    [[cookcc::lex (R"(.|\n)")]]
    void other () { std::cout << "*" << yyText () << "*\n"; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    [[cookcc::lex ("^abc", state = "TEST")]]
    void testBol ()
    {
        std::cout << "-" << yyText () << " " << std::boolalpha << yyIsBOL () << "-\n";
    }

    [[cookcc::lex ("abc", state = "TEST")]]
    [[cookcc::lex (R"(.|\n)", state = "TEST")]]
    void testOther () { std::cout << "-" << yyText () << "-\n"; }

    [[cookcc::lex ("<<EOF>>", state = "TEST")]]
    int testEof () { return 0; }
};
