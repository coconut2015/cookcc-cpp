// Test: another class with the same output.
#include "calc_lexer.h"

class [[cookcc::option (base = CalcLexer, output = "calc_lexer.h")]] Other : public CalcLexer<Other>
{
public:
    [[cookcc::lex ("[0-9]+")]]
    void number () {}

    [[cookcc::lex ("[^0-9]")]]
    void other () {}
};
