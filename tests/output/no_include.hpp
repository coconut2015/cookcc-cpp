// Test: no #include.

class [[cookcc::option (base = CalcLexer, output = "calc_lexer.h")]] Calc : public CalcLexer<Calc>
{
public:
    [[cookcc::lex ("[0-9]+")]]
    void number () {}

    [[cookcc::lex ("[^0-9]")]]
    void other () {}
};
