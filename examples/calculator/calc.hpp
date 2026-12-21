// A calculator: each line is an expression, and its value is printed.
#pragma once

#include "calc_parser.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = CalcParser, output = "calc_parser.hpp", start = program)]]
Calc : public CalcParser<Calc>
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        NUMBER [[cookcc::token_name ("a number")]],
        ADD [[cookcc::left]], SUB,
        MUL [[cookcc::left]], DIV
    };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number () { return std::stol (std::string (yyText ())); }

    [[cookcc::lex ("'+'", token = ADD)]]
    [[cookcc::lex ("'-'", token = SUB)]]
    [[cookcc::lex ("'*'", token = MUL)]]
    [[cookcc::lex ("'/'", token = DIV)]]
    [[cookcc::lex ("[ \t\r]+")]]
    void skip () {}

    [[cookcc::lex (R"([()\n])")]]
    int opChar () { return yyText ()[0]; }

    // any other character is an error
    [[cookcc::lex (".")]]
    void errorChar () { std::cerr << "unexpected character '" << yyText () << "'\n"; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "line*")]]
    [[cookcc::rule (line, "'\\n'")]]
    [[cookcc::rule (line, "error '\\n'")]]
    void nothing () {}

    [[cookcc::rule (line, "expr '\\n'", args = 1)]]
    void print (long value) { std::cout << value << "\n"; }

    [[cookcc::rule (expr, "NUMBER")]]
    [[cookcc::rule (expr, "'(' expr ')'", args = 2)]]
    long same (long a) { return a; }

    [[cookcc::rule (expr, "expr ADD expr", args = (1, 3))]]
    long add (long a, long b) { return a + b; }

    [[cookcc::rule (expr, "expr SUB expr", args = (1, 3))]]
    long sub (long a, long b) { return a - b; }

    [[cookcc::rule (expr, "expr MUL expr", args = (1, 3))]]
    long mul (long a, long b) { return a * b; }

    [[cookcc::rule (expr, "expr DIV expr", args = (1, 3))]]
    long div (long a, long b) { return a / b; }
};
