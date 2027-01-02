// CookCC tests/java/lexer/states/tight.xcc: patterns shared among several states.

#include "tight_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = TightLexer, output = "tight_lexer.hpp")]]
Tight : public TightLexer<Tight>
{
public:
    [[cookcc::shortcut (ws, "[ \t]")]]
    [[cookcc::lex (R"(\n)", state = "INITIAL,BLOCKCOMMENT")]]
    [[cookcc::lex ("{ws}", state = "INITIAL,BLOCKCOMMENT")]]
    void space () { std::cout << "-[" << yyText () << "]-\n"; }

    [[cookcc::lex (R"("/*")")]]
    void startComment ()
    {
        yyEcho ();
        yyBegin (BLOCKCOMMENT);
    }

    [[cookcc::lex ("<<EOF>>")]]
    int end () { return 0; }

    [[cookcc::lex (R"("*/")", state = "BLOCKCOMMENT")]]
    void endComment ()
    {
        yyEcho ();
        yyBegin (INITIAL);
    }

    [[cookcc::lex ("<<EOF>>", state = "BLOCKCOMMENT")]]
    int endInComment () { return 0; }

    [[cookcc::lex (".", state = "BLOCKCOMMENT,INITIAL")]]
    void ignore () {}
};
