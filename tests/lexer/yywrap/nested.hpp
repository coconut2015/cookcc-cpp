// CookCC's LexerStateTest.testWrap: with yywrap, the lexer goes back through one input at a time.
// It reads one char ahead, so it leaves an input before the action of the last token.

#include "nested_lexer.hpp"

#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = NestedLexer, output = "nested_lexer.hpp", yywrap = true)]]
Nested : public NestedLexer<Nested>
{
public:
    [[cookcc::lex ("[0-9]")]]
    void include ()
    {
        char c = yyText ()[0];
        show ();
        yyPushInput (std::string_view (c == '1' ? "b2cc" : c == '2' ? "d3" : ""));
    }

    [[cookcc::lex (R"(.|\n)")]]
    void show () { std::cout << " " << yyText () << "@" << yyInputStackSize (); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        std::cout << " EOF\n";
        return 0;
    }

    bool yyWrap ()
    {
        if (yyInputStackSize () == 0)
        {
            return true;
        }
        std::cout << " pop";
        yyPopInput ();
        return false;
    }

    static int testMain (int, char**)
    {
        for (const char* input : {"a1z", "1", "3", ""})
        {
            for (std::size_t size : {4096, 1})
            {
                Nested lexer;
                lexer.yySetBufferSize (size);
                lexer.yySetInput (std::string_view (input));
                std::cout << "'" << input << "' ->";
                lexer.yyLex ();
            }
        }
        return 0;
    }
};
