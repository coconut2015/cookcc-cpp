// A lexer that returns tokens with values (docs_src/guide/lexer.rst).
#include "tokens_lexer.hpp"

#include <iostream>
#include <string>
#include <string_view>

class [[cookcc::option (base = TokensLexer, output = "tokens_lexer.hpp")]]
Tokens : public TokensLexer<Tokens>
{
public:
    enum class [[cookcc::tokens]]
    Token { NUMBER, NAME, ARROW };

    // a token with a value
    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number () { return std::stol (std::string (yyText ())); }

    [[cookcc::lex ("[a-z]+", token = NAME)]]
    std::string_view name () { return yyText (); }

    // a token without one
    [[cookcc::lex ("'->'", token = ARROW)]]
    void arrow () {}

    // a character as its own token
    [[cookcc::lex ("[(),]")]]
    int punctuation () { return yyText ()[0]; }

    // nothing to return: go on with the next match
    [[cookcc::lex (R"([ \t\r\n]+)")]]
    void space () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void end () {}
};

// [loop]
void
printTokens (std::istream& in)
{
    Tokens lexer;
    lexer.yySetInput (in);
    while (int token = lexer.yyLex ())
    {
        if (token == Tokens::yyTokenValue (Tokens::Token::NUMBER))
        {
            std::cout << "number " << std::get<long> (lexer.yyValue ()) << "\n";
        }
        else if (token == Tokens::yyTokenValue (Tokens::Token::NAME))
        {
            std::cout << "name " << std::get<std::string_view> (lexer.yyValue ()) << "\n";
        }
        else
        {
            std::cout << "'" << lexer.yyText () << "'\n";
        }
    }
}
// [loop end]

#include <fstream>

#define GRAMMAR_HAS_MAIN

struct TokensMain
{
    static int testMain (int, char** argv)
    {
        std::ifstream in (argv[1], std::ios::binary);
        printTokens (in);
        return 0;
    }
};
