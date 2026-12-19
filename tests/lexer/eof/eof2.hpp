// CookCC tests/java/lexer/eof/eof2.xcc: <<EOF>> at the end of a pattern.

#include "eof2_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = Eof2Lexer, output = "eof2_lexer.hpp",
                        lexer_table = "ecs")]] Eof2 : public Eof2Lexer<Eof2>
{
public:
    [[cookcc::lex ("f<<EOF>>")]]
    void f () { std::cout << "*" << yyText () << "*"; }

    [[cookcc::lex (R"(.|\n)")]]
    void other () { echo (); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        std::cout << "[[EOF]]\n";
        return 0;
    }
};
