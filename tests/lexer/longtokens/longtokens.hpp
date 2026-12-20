// Long tokens of all kinds, with the option for them: tokens that end at each place of the skipping
// loop, states that a char leaves and that lead back, and a match that has to go back over many chars.

#include "longtokens_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = LongTokensLexer, output = "longtokens_lexer.hpp", long_tokens = true)]]
LongTokens : public LongTokensLexer<LongTokens>
{
public:
    [[cookcc::lex (R"p("/*"([^*]|"*"+[^*/])*"*"+"/")p")]]
    void comment () { show ("comment"); }

    [[cookcc::lex (R"p(\"([^"\\\n]|\\.)*\")p")]]
    void string () { show ("string"); }

    [[cookcc::lex ("[a-z_]+")]]
    void name () { show ("name"); }

    [[cookcc::lex ("[0-9]+(\"...\"[0-9]+)?")]]
    void range () { show ("range"); }

    // needs the ';', and goes back to one '=' without it
    [[cookcc::lex ("=")]]
    [[cookcc::lex ("=[ ]*;")]]
    void assign () { show ("assign"); }

    [[cookcc::lex (R"([ \t\n]+)")]]
    void space () { show ("space"); }

    [[cookcc::lex (".")]]
    void other () { show ("other"); }

private:
    void show (const char* kind) { std::cout << kind << " " << yyLength () << "\n"; }
};
