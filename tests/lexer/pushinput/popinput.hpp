// CookCC tests/java/lexer/pushinput/popinput.xcc: yyPopInput () called from an action while the
// buffer is smaller than the restored characters, so the buffer is replaced in the middle of
// yyLex ().

#include "popinput_lexer.hpp"

#include <deque>
#include <fstream>
#include <iostream>
#include <string>

class [[cookcc::option (base = PopInputLexer, output = "popinput_lexer.hpp",
                        line_mode = true, yywrap = true)]] PopInput
    : public PopInputLexer<PopInput>
{
public:
    [[cookcc::lex (R"(^#tiny\ [^\n]+)")]]
    void tiny ()
    {
        m_files.emplace_back (std::string (yyText ().substr (6)), std::ios::binary);
        yyPushInput (m_files.back ());
        setBufferSize (2);
    }

    [[cookcc::lex ("^#end")]]
    void end () { yyPopInput (); }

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
            yyPopInput ();
            return false;
        }
        return true;
    }

private:
    std::deque<std::ifstream> m_files;
};
