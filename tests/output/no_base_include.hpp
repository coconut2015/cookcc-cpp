// Test: no base, and the #include of the output, which is not written yet.

#include "calc_lexer.h"

class [[cookcc::option (output = "calc_lexer.h")]]
Calc
{
public:
    [[cookcc::lex ("[0-9]+")]]
    void number () {}
};
