// CookCC tests/java/lexer/position/reset.xcc: yyReset (), yyResetBuffer (), yySetBufferSize (),
// yyPushInput () without a name and the default rule all keep the positions right.
#include "reset_lexer.hpp"

#include <deque>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#define GRAMMAR_HAS_MAIN

// There is no rule for the other characters, so the default rule echoes them. It matches line
// breaks, which the positions count.
class [[cookcc::option (base = ResetLexer, output = "reset_lexer.hpp",
                        position = true, line_mode = true, yywrap = true)]]
Reset : public ResetLexer<Reset>
{
public:
    [[cookcc::lex ("^#")]]
    void hash () { print ("HASH"); }

    [[cookcc::lex ("(?<key>[a-z]+)=(?<value>[0-9]+)")]]
    void set ()
    {
        print ("SET " + std::string (yyText ("key")) + " to " + std::string (yyText ("value")));
    }

    [[cookcc::lex (R"("!include")")]]
    void include ()
    {
        print ("INCLUDE");
        m_files.emplace_back ("include.txt", std::ios::binary);
        yyPushInput (m_files.back ());
    }

    [[cookcc::lex (R"("!drop")")]]
    void drop ()
    {
        print ("DROP");
        yyResetBuffer ();
    }

    [[cookcc::lex (R"("!stop")")]]
    int stop ()
    {
        print ("STOP");
        return 1;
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

    static int testMain (int, char** argv)
    {
        Reset lexer;
        std::ifstream first (argv[1], std::ios::binary);
        lexer.yySetInput (first, argv[1]);
        lexer.scan ();

        // everything starts again, on the same lexer
        lexer.yyReset ();
        lexer.yySetBufferSize (16);
        std::ifstream second (argv[1], std::ios::binary);
        lexer.yySetInput (second, "again");
        lexer.scan ();

        // the buffer size cannot change while there are characters in the buffer
        try
        {
            lexer.yySetBufferSize (32);
        }
        catch (const std::logic_error&)
        {
            // Java's message
            std::cout << "== Cannot change lexer buffer size at this moment.\n";
        }
        lexer.scan ();
        return 0;
    }

private:
    void scan ()
    {
        // the actions print too
        int token = yyLex ();
        std::cout << "== returned " << token << "\n";
    }

    void print (const std::string& text)
    {
        std::cout << "<" << yyInputName () << ":" << yyLine () << ":" << yyColumn () << "@"
                  << yyOffset () << " line " << yyGetLineNumber () << " " << text << ">\n";
    }

    std::deque<std::ifstream> m_files;
};
