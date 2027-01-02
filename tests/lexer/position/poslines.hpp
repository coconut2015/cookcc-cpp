// CookCC tests/java/lexer/position/linemode.xcc: positions together with line mode, where
// yyGetLineNumber () counts the lines of all inputs and yyLine () those of the current one.
#include "poslines_lexer.hpp"

#include <deque>
#include <fstream>
#include <iostream>
#include <string>

class [[cookcc::option (base = PosLinesLexer, output = "poslines_lexer.hpp",
                        position = true, line_mode = true, yywrap = true)]]
PosLines : public PosLinesLexer<PosLines>
{
public:
    [[cookcc::lex (R"(^#include\ [a-z.]+\n)")]]
    void include ()
    {
        std::string name (yyText ().substr (9, yyLength () - 10));
        m_files.emplace_back (name, std::ios::binary);
        yyPushInput (m_files.back (), name);
    }

    [[cookcc::lex (R"([^ \n]+)")]]
    void word ()
    {
        // Java prints null for no name
        std::cout << (yyInputName ().empty () ? "null" : yyInputName ()) << ":" << yyLine () << ":"
                  << yyColumn () << " line " << yyGetLineNumber () << " " << yyText () << "\n";
    }

    [[cookcc::lex (R"(.|\n)")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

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
