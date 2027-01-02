// An action can change the input and still use the text of its token. Not from CookCC:
// tokentext.output was checked by hand.

#include "tokentext_lexer.hpp"

#include "../driver_input.hpp"

#include <iostream>
#include <stdexcept>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = TokenTextLexer, output = "tokentext_lexer.hpp")]]
TokenText : public TokenTextLexer<TokenText>
{
public:
    [[cookcc::lex ("push(?<digit>[0-9])")]]
    void push ()
    {
        yyPushInput (std::string_view ("in"));
        show ("push");
        std::cout << "digit " << yyText ("digit") << "\n";
    }

    [[cookcc::lex ("pop")]]
    void pop ()
    {
        yyPopInput ();
        show ("pop");
    }

    [[cookcc::lex ("drop")]]
    void drop ()
    {
        yyResetBuffer ();
        show ("drop");
        try
        {
            yyLess (5);
            std::cout << "no exception\n";
        }
        catch (const std::out_of_range& ex)
        {
            std::cout << ex.what () << "\n";
        }
        // nothing is left in the buffer now
        yySetBufferSize (2);
        show ("size");
    }

    [[cookcc::lex ("[a-z]+")]]
    void word () { show ("word"); }

    [[cookcc::lex (" ")]]
    void space () {}

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        show ("end");
        if (yyInputStackSize () == 0)
        {
            return 0;
        }
        yyPopInput ();
        show ("end");
        return 1;
    }

    static int testMain (int, char**)
    {
        TokenText lexer;
        std::cout << "before: '" << lexer.yyText () << "'\n";
        for (const char* text : {"push1 after", "a push2", "one drop two"})
        {
            lexer.yyReset ();
            lexer.yySetInput (std::string_view (text));
            while (lexer.yyLex () != 0)
            {
            }
        }
        // from a pushed input back to the one before it, in the middle of both
        TokenText nested;
        nested.yySetInput (std::string_view ("xy z"));
        nested.yyPushInput (std::string_view ("b pop c "));
        nested.yyLex ();
        return 0;
    }

private:
    void show (const char* what)
    {
        std::cout << what << " '" << yyText () << "' " << yyText ().size () << " " << yyLength ()
                  << "\n";
    }
};
