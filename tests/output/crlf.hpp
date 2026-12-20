// Test: the #include keeps CRLF.
#ifndef CRLF_HPP
#define CRLF_HPP

#include <string>
#include <vector>

class [[cookcc::option (base = CalcLexer, output = "calc_lexer.h")]]
Calc : public CalcLexer<Calc>
{
public:
    [[cookcc::lex ("[0-9]+")]]
    void number () {}

    [[cookcc::lex ("[^0-9]")]]
    void other () {}
};

#endif // CRLF_HPP
