// Lexer states and a shortcut (docs_src/guide/lexer.rst): takes the comments out of C code.
#include "comments_lexer.hpp"

class [[cookcc::option (base = CommentsLexer, output = "comments_lexer.hpp")]]
    Comments : public CommentsLexer<Comments>
{
public:
    [[cookcc::shortcut (escape, R"(\\(.|\n))")]]
    [[cookcc::lex (R"p(\"([^"\\\n]|{escape})*\")p")]]
    [[cookcc::lex (R"(.|\n)")]]
    void copy () { echo (); }

    [[cookcc::lex (R"("//"[^\n]*)")]]
    void lineComment () {}

    [[cookcc::lex (R"("/*")")]]
    void startComment () { begin (COMMENT); }

    [[cookcc::lex (R"("*/")", state = "COMMENT")]]
    void endComment () { begin (INITIAL); }

    [[cookcc::lex (R"([^*]+|"*")", state = "COMMENT")]]
    void comment () {}

    [[cookcc::lex ("<<EOF>>", state = "INITIAL,COMMENT")]]
    int end () { return 0; }
};
