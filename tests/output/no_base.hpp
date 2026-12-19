// Test: no base.

class [[cookcc::option (output = "calc_lexer.h")]] Calc
{
public:
    [[cookcc::lex ("[0-9]+")]]
    void number () {}
};
