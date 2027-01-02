// Without a parser, yyValue () is the value of the last token, and not of one before it. Not from
// CookCC: novalue.output was checked by hand.

#include "novalue_lexer.hpp"

#include "../driver_input.hpp"

#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = NoValueLexer, output = "novalue_lexer.hpp")]]
NoValue : public NoValueLexer<NoValue>
{
public:
    enum class [[cookcc::tokens]]
    Token { NUMBER, PLUS };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    std::string number () { return std::string (yyText ()); }

    [[cookcc::lex ("[+]", token = PLUS)]]
    void plus () {}

    [[cookcc::lex ("[-*]")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    static int testMain (int, char**)
    {
        NoValue lexer;
        lexer.yySetInput (std::string_view ("+1+23*4"));
        int token = 0;
        do
        {
            token = lexer.yyLex ();
            std::cout << "'" << lexer.yyText () << "' ";
            const auto& value = lexer.yyValue ();
            if (std::holds_alternative<std::monostate> (value))
            {
                std::cout << "no value\n";
            }
            else
            {
                std::cout << std::get<std::string> (value) << "\n";
            }
        } while (token != 0);
        return 0;
    }
};
