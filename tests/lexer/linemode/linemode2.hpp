// CookCC tests/java/lexer/linemode/linemode2.xcc: line mode, where no token goes past a '\n'.

#include "linemode2_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = LineMode2Lexer, output = "linemode2_lexer.hpp",
                        lexer_table = "ecs", line_mode = true)]] LineMode2
    : public LineMode2Lexer<LineMode2>
{
public:
    [[cookcc::lex ("a.*b")]]
    void one () { std::cout << 1; }

    [[cookcc::lex (R"(\r)")]]
    void cr () {}

    [[cookcc::lex (R"(\n)")]]
    void newline () { std::cout << 2 << "\n"; }

    [[cookcc::lex (".")]]
    void other () { echo (); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
