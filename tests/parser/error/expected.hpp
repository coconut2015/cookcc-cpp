// The expected tokens of a message, for a token that the parser reduces rules on before it finds
// out that it fits nowhere: they are those that could have come instead of it. A ? prints the
// tokens that can come next, from the lexer.

#include "expected_parser.hpp"

#include <iostream>

class [[cookcc::option (base = ExpectedParser, output = "expected_parser.hpp", start = program)]]
Expected : public ExpectedParser<Expected>
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        X, IF, ELSE,
        LT [[cookcc::nonassoc]]
    };

    [[cookcc::lex ("if", token = IF)]]
    [[cookcc::lex ("else", token = ELSE)]]
    [[cookcc::lex ("[a-z]", token = X)]]
    [[cookcc::lex ("<", token = LT)]]
    void token () {}

    [[cookcc::lex (R"([\[\]()';])")]]
    int punctuation () { return yyText ()[0]; }

    [[cookcc::lex (R"(\?)")]]
    void show ()
    {
        std::cout << "next:";
        for (int token : yyGetExpectedTokens ())
        {
            std::cout << " " << yyGetTokenName (token);
        }
        std::cout << "\n";
    }

    [[cookcc::lex (R"(.|\n)")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "")]]
    void start () {}

    [[cookcc::rule (program, "program stmt ';'")]]
    void accept () { std::cout << "stmt\n"; }

    [[cookcc::rule (program, "program error ';'")]]
    void recover () { std::cout << "error\n"; }

    [[cookcc::rule (stmt, "expr")]]
    [[cookcc::rule (stmt, "'[' stmt ']'")]]
    [[cookcc::rule (stmt, "IF stmt")]]
    [[cookcc::rule (stmt, "IF stmt ELSE stmt")]]
    void stmt () {}

    [[cookcc::rule (expr, "X")]]
    [[cookcc::rule (expr, "expr LT expr")]]
    [[cookcc::rule (expr, "'(' expr ')'")]]
    [[cookcc::rule (expr, R"('\'' X '\'')")]]
    void expr () {}
};
