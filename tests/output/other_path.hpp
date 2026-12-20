// Test: another path to the output counts as including it.
#include <x/calc_lexer.h>

class [[cookcc::option (base = CalcLexer, output = "gen/x/calc_lexer.h")]]
Calc : public CalcLexer<Calc>
{
public:
    [[cookcc::lex ("[0-9]+")]]
    void number () {}

    [[cookcc::lex ("[^0-9]")]]
    void other () {}
};
