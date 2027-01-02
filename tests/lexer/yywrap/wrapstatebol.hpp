// CookCC's LexerWrapStateTest, with ^ and yySetBOL () in yyWrap (). See wrapstate.hpp.

#include "run_wrap.hpp"
#include "wrapstatebol_lexer.hpp"

#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = WrapStateBOLLexer, output = "wrapstatebol_lexer.hpp",
                        yywrap = true)]]
WrapStateBOL : public WrapStateBOLLexer<WrapStateBOL>, public WrapRunner<WrapStateBOL>
{
public:
    [[cookcc::lex ("^a")]]
    void atBOL () { add ("I^"); }

    [[cookcc::lex ("ab?")]]
    [[cookcc::lex ("1(23)?")]]
    [[cookcc::lex (R"(\n)")]]
    void token () { add ("I"); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        add ("I");
        return 0;
    }

    [[cookcc::lex ("^a", state = "S")]]
    void atBOLS () { add ("S^"); }

    [[cookcc::lex ("ab?", state = "S")]]
    [[cookcc::lex ("1(23)?", state = "S")]]
    [[cookcc::lex (R"(\n)", state = "S")]]
    void tokenS () { add ("S"); }

    [[cookcc::lex ("<<EOF>>", state = "S")]]
    int eofS ()
    {
        add ("S");
        return 0;
    }

    bool yyWrap () { return wrap (); }

    void beginS () { yyBegin (S); }

    static int testMain (int, char**)
    {
        run ("begin", "");
        run ("begin", "\n");
        run ("begin", "1");
        run ("begin", "11");
        run ("begin", "a");
        run ("across", "12");
        run ("across2", "1");
        run ("end", "");
        run ("end", "1");
        run ("end", "1\n");
        run ("pop", "");
        run ("poptext", "1");
        run ("readfail0", "12");
        run ("readfail1", "12");
        run ("throw", "12");
        run ("throwbegin", "1");
        run ("drop", "1");
        run ("push", "1");
        run ("reset", "1");
        run ("bol", "");
        run ("bol", "\n");
        run ("bol", "1");
        run ("notbol", "");
        run ("notbol", "\n");
        run ("notbol", "1");
        return 0;
    }
};
