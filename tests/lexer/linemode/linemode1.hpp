// CookCC tests/java/lexer/linemode/linemode1.xcc: line mode, where no token goes past a '\n'.

#include "linemode1_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = LineMode1Lexer, output = "linemode1_lexer.hpp",
                        lexer_table = "ecs", line_mode = true)]] LineMode1
    : public LineMode1Lexer<LineMode1>
{
public:
    [[cookcc::lex ("a.*b")]]
    void one () { std::cout << 1; }

    [[cookcc::lex (R"(a(.|\n)*b)")]]
    void two () { std::cout << 2; }

    [[cookcc::lex (R"(.|\n)")]]
    void other () { echo (); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
