// Test: the #include goes after the last one.
#ifndef AFTER_INCLUDE_HPP
#define AFTER_INCLUDE_HPP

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

#endif // AFTER_INCLUDE_HPP
