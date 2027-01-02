// As tokentext in tests/lexer/api, with positions, yyWrap (), yySetBOL () in it, and patterns with
// ^: the places that the lexer keeps have to move with the text in the buffer. Not from CookCC:
// textbol.output was checked by hand.

#include "textbol_lexer.hpp"

#include "../driver_input.hpp"

#include <iostream>
#include <string>
#include <vector>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = TextBolLexer, output = "textbol_lexer.hpp", position = true,
                        yywrap = true, utf8 = true)]]
TextBol : public TextBolLexer<TextBol>
{
public:
    [[cookcc::lex ("push")]]
    void push ()
    {
        yyPushInput (std::string_view ("in\n"), "pushed");
        show ("push");
    }

    [[cookcc::lex ("pop")]]
    void pop ()
    {
        yyPopInput ();
        show ("pop");
    }

    [[cookcc::lex ("^[a-z]+")]]
    [[cookcc::lex ("^!")]]
    void first () { show ("first"); }

    [[cookcc::lex ("[a-z]+")]]
    [[cookcc::lex ("!")]]
    void word () { show ("word"); }

    [[cookcc::lex ("[ \n]")]]
    void space () {}

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    bool yyWrap ()
    {
        if (yyInputStackSize () == 0)
        {
            return true;
        }
        yyPopInput ();
        yySetBOL (m_bol);
        return false;
    }

    static int testMain (int, char**)
    {
        for (bool bol : {false, true})
        {
            run (bol, {"x push!after\nlast"});
            run (bol, {"one two", " pop!three "});
            // yyWrap () is called before the action: it looks for more letters
            run (bol, {"one", "!mid ", "pop"});
            run (bol, {"one", "!mid ", "push"});
        }
        return 0;
    }

private:
    static void run (bool bol, const std::vector<const char*>& inputs)
    {
        std::cout << "-- " << bol << "\n";
        TextBol lexer;
        lexer.m_bol = bol;
        lexer.yySetInput (std::string_view (inputs[0]), "input 1");
        for (std::size_t i = 1; i < inputs.size (); ++i)
        {
            lexer.yyPushInput (std::string_view (inputs[i]), "input " + std::to_string (i + 1));
        }
        lexer.yyLex ();
    }

    void show (const char* what)
    {
        std::cout << what << " '" << yyText () << "' " << yyInputName () << " " << yyLine () << ":"
                  << yyColumn () << "-" << yyEndLine () << ":" << yyEndColumn () << "\n";
    }

    bool m_bol = false;
};
