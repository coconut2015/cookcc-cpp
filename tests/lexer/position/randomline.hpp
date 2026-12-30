// CookCC's LexerPositionTest in line mode: see run_position.hpp.
#include "randomline_lexer.hpp"

#include "run_position.hpp"

#include <stdexcept>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = RandomLineLexer, output = "randomline_lexer.hpp",
                        position = true, yywrap = true, line_mode = true)]]
RandomLine : public RandomLineLexer<RandomLine>, public PositionRunner<RandomLine>
{
public:
    [[cookcc::lex ("[a-z]+")]]
    int word ()
    {
        token ();
        return 1;
    }

    [[cookcc::lex ("#end;")]]
    void leave () { end (); }

    [[cookcc::lex ("#(inner|empty|last|f[1-3]);")]]
    void enter () { include (); }

    [[cookcc::lex (R"(@(.|\n){3})")]]
    void less ()
    {
        // back to one or two chars
        yyLess (yyText ()[1] == '\n' ? 2 : 1);
        token ();
    }

    [[cookcc::lex (R"([0-9]+/\n[a-z])")]]
    [[cookcc::lex (R"("%%"/(\n)*[0-9])")]]
    [[cookcc::lex ("[0-9]+$")]]
    int number ()
    {
        token ();
        return 2;
    }

    [[cookcc::lex ("!")]]
    void fail () { throw std::runtime_error ("fail"); }

    [[cookcc::lex (R"("<"[^>]*">")")]]
    [[cookcc::lex (R"([ \n]+)")]]
    [[cookcc::lex (R"(.|\n)")]]
    void other () { token (); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        token ();
        return 0;
    }

    bool yyWrap () { return wrap (); }

    static int testMain (int, char**)
    {
        runAll ();
        return 0;
    }
};
