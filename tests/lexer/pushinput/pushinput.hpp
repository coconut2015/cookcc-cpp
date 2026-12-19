// CookCC tests/java/lexer/pushinput/pushinput.xcc: nested includes, with yyWrap () calling yyPopInput ().

#include "pushinput_lexer.hpp"

#include <deque>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

class [[cookcc::option (base = PushInputLexer, output = "pushinput_lexer.hpp",
                        yywrap = true)]] PushInput : public PushInputLexer<PushInput>
{
public:
    [[cookcc::shortcut (optws, "[ \t]*")]]
    [[cookcc::lex ("^{optws}#{optws}include{optws}")]]
    void include () { begin (INCLUDE); }

    [[cookcc::lex (R"(.|\n)")]]
    void other () { echo (); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        std::cout << "[[EOF]]\n";
        return 0;
    }

    [[cookcc::lex (R"([^\r\n]+)", state = "INCLUDE")]]
    void file ()
    {
        m_files.emplace_back (std::string (yyText ()), std::ios::binary);
        yyPushInput (m_files.back ());
        begin (INITIAL);
    }

    [[cookcc::lex (R"(.|\n)", state = "INCLUDE")]]
    [[cookcc::lex ("<<EOF>>", state = "INCLUDE")]]
    void missing () { throw std::runtime_error ("missing include file name"); }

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
    // a deque, so that the streams do not move while the lexer reads them
    std::deque<std::ifstream> m_files;
};
