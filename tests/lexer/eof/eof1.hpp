// CookCC tests/java/lexer/eof/eof1.xcc: trailing context of <<EOF>>.

#include "eof1_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = Eof1Lexer, output = "eof1_lexer.hpp",
                        lexer_table = "ecs")]] Eof1 : public Eof1Lexer<Eof1>
{
public:
    [[cookcc::lex ("f/<<EOF>>")]]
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
