// Without a parser, a value can be a std::string_view: the text is valid until the next yyLex ().
// Not from CookCC: view.output was checked by hand.

#include "view_lexer.hpp"

#include "../driver_input.hpp"

#include <iostream>
#include <string_view>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = ViewLexer, output = "view_lexer.hpp")]]
View : public ViewLexer<View>
{
public:
    enum class [[cookcc::tokens]]
    Token { WORD };

    [[cookcc::lex ("[a-z]+", token = WORD)]]
    std::string_view word () { return yyText (); }

    [[cookcc::lex (R"(.|\n)")]]
    void skip () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    static int testMain (int argc, char** argv)
    {
        DriverInput input (argc, argv);
        View lexer;
        input.setUp (lexer);
        while (lexer.yyLex () != 0)
        {
            std::cout << std::get<std::string_view> (lexer.yyValue ()) << "\n";
        }
        return 0;
    }
};
