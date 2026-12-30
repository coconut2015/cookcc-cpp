// CookCC tests/java/lexer/position/position.xcc: tokens that span lines, trailing context,
// yyLess () and an include with a name.
#include "position_lexer.hpp"

#include <deque>
#include <fstream>
#include <iostream>
#include <string>

class [[cookcc::option (base = PositionLexer, output = "position_lexer.hpp",
                        position = true, yywrap = true)]]
Position : public PositionLexer<Position>
{
public:
    [[cookcc::lex (R"(#include\ [a-z.]+)")]]
    void include ()
    {
        std::string name (yyText ().substr (9));
        print ("INCLUDE");
        m_files.emplace_back (name, std::ios::binary);
        yyPushInput (m_files.back (), name);
        // the token keeps its position
        print ("PUSHED");
    }

    [[cookcc::lex ("[a-z]+")]]
    void word () { print ("WORD"); }

    [[cookcc::lex (R"([0-9]+/\n)")]]
    void last () { print ("LAST"); }

    [[cookcc::lex ("[0-9]+")]]
    void number () { print ("NUMBER"); }

    [[cookcc::lex (R"(\"[^"]*\")")]]
    void string () { print ("STRING"); }

    [[cookcc::lex (R"("<<"(.|\n))")]]
    void less ()
    {
        yyLess (1);
        print ("LESS");
    }

    [[cookcc::lex (R"([ \t\n]+)")]]
    void ignore () {}

    [[cookcc::lex (".")]]
    void other () { print ("OTHER"); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        print ("EOF");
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
    void print (const char* type)
    {
        std::cout << (yyInputName ().empty () ? "" : yyInputName () + ": ") << yyLine () << ":"
                  << yyColumn () << "-" << yyEndLine () << ":" << yyEndColumn () << " " << type
                  << " [" << yyOffset () << "," << yyEndOffset () << ")\n";
    }

    std::deque<std::ifstream> m_files;
};
