// CookCC tests/java/lexer/pushinput/pushfirst.xcc: yyPushInput () before the first yyLex (), then
// yyPopInput () through yyWrap ().

#include "pushfirst_lexer.hpp"

#include <fstream>
#include <iostream>

class [[cookcc::option (base = PushFirstLexer, output = "pushfirst_lexer.hpp",
                        yywrap = true)]] PushFirst
    : public PushFirstLexer<PushFirst>
{
public:
    [[cookcc::lex (R"(.|\n)")]]
    void other () { echo (); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        std::cout << "[[EOF]]\n";
        return 0;
    }

    bool yyWrap ()
    {
        if (yyInputStackSize () > 0)
        {
            std::cout << "[[POP]]\n";
            yyPopInput ();
            return false;
        }
        return true;
    }

    // the test's own main (): see driver.cpp
    static int testMain (int, char** argv)
    {
        std::ifstream in (argv[1], std::ios::binary);
        std::ifstream first ("pushfirst.txt", std::ios::binary);
        PushFirst lexer;
        lexer.setInput (in);
        lexer.yyPushInput (first);
        lexer.yyLex ();
        return 0;
    }
};

#define GRAMMAR_HAS_MAIN
