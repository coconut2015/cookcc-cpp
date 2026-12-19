// CookCC tests/java/lexer/linemode/linemode3.xcc: line mode, where no token goes past a '\n'.

#include "linemode3_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = LineMode3Lexer, output = "linemode3_lexer.hpp",
                        lexer_table = "ecs", line_mode = true)]] LineMode3
    : public LineMode3Lexer<LineMode3>
{
public:
    [[cookcc::lex ("a.*b")]]
    void one () { std::cout << 1 << "\n"; }

    [[cookcc::lex (R"(a(.|\n)*b)")]]
    void two () { std::cout << 2 << "\n"; }

    [[cookcc::lex (R"(.|\n)")]]
    void other () { std::cout << "line " << getLineNumber () << ": " << yyText () << "\n"; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
