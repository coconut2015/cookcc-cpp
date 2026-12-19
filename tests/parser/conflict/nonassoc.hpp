// CookCC's tests/java/parser/conflict/nonassoc: "a < b < c" is a syntax error.
// The operators are named tokens, so nonassoc.output lists '+' after ';', unlike the Java output.

#include "nonassoc_parser.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = NonAssocParser, output = "nonassoc_parser.hpp",
                        start = program)]] NonAssoc
    : public NonAssocParser<NonAssoc>
{
public:
    enum class [[cookcc::tokens]] Token
    {
        X,
        LT [[cookcc::nonassoc, cookcc::token_name ("'<'")]],
        ADD [[cookcc::left, cookcc::token_name ("'+'")]]
    };

    [[cookcc::lex ("[a-z]", token = X)]]
    std::string x () { return std::string (yyText ()); }

    [[cookcc::lex ("'<'", token = LT)]]
    [[cookcc::lex ("'+'", token = ADD)]]
    void op () {}

    [[cookcc::lex (";")]]
    int punctuation () { return yyText ()[0]; }

    [[cookcc::lex (R"(.|\n)")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "stmt_list")]]
    [[cookcc::rule (stmt_list, "")]]
    void program () {}

    [[cookcc::rule (stmt_list, "stmt_list expr ';'", args = 2)]]
    void print (const std::string& e) { std::cout << e << "\n"; }

    [[cookcc::rule (expr, "expr LT expr", args = (1, 3))]]
    std::string less (std::string a, std::string b) { return "(" + a + " < " + b + ")"; }

    [[cookcc::rule (expr, "expr ADD expr", args = (1, 3))]]
    std::string add (std::string a, std::string b) { return "(" + a + " + " + b + ")"; }

    [[cookcc::rule (expr, "X")]]
    std::string expr (std::string a) { return a; }
};
