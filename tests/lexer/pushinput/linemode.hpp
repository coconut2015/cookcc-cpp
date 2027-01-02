// CookCC tests/java/lexer/pushinput/linemode.xcc: the same grammar in line mode, where an included file that ends with a new line reaches its end at the start of a token.

#include "linemode_lexer.hpp"

#include <deque>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

class [[cookcc::option (base = LineModePushLexer, output = "linemode_lexer.hpp",
                        line_mode = true, yywrap = true)]]
LineModePush : public LineModePushLexer<LineModePush>
{
public:
    [[cookcc::shortcut (optws, "[ \t]*")]]
    [[cookcc::lex ("^{optws}#{optws}include{optws}")]]
    void include () { yyBegin (INCLUDE); }

    [[cookcc::lex (R"(.|\n)")]]
    void other () { yyEcho (); }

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
        yyBegin (INITIAL);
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
