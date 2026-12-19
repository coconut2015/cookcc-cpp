// CookCC's tests/java/parser/conflict/dangling: an ELSE without a precedence binds to the nearest IF.

#include "dangling_parser.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = DanglingParser, output = "dangling_parser.hpp",
                        start = program)]] Dangling
    : public DanglingParser<Dangling>
{
public:
    enum class [[cookcc::tokens]] Token { IF, THEN, ELSE, X };

    [[cookcc::lex ("if", token = IF)]]
    [[cookcc::lex ("then", token = THEN)]]
    [[cookcc::lex ("else", token = ELSE)]]
    void keyword () {}

    [[cookcc::lex ("[a-z]", token = X)]]
    std::string x () { return std::string (yyText ()); }

    [[cookcc::lex (";")]]
    int punctuation () { return yyText ()[0]; }

    [[cookcc::lex (R"(.|\n)")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "stmt_list")]]
    [[cookcc::rule (stmt_list, "")]]
    void program () {}

    [[cookcc::rule (stmt_list, "stmt_list stmt ';'", args = 2)]]
    void print (const std::string& s) { std::cout << s << "\n"; }

    [[cookcc::rule (stmt, "IF X THEN stmt", args = (2, 4))]]
    std::string ifThen (std::string a, std::string b) { return "{if " + a + " then " + b + "}"; }

    [[cookcc::rule (stmt, "IF X THEN stmt ELSE stmt", args = (2, 4, 6))]]
    std::string ifThen (std::string a, std::string b, std::string c)
    {
        return "{if " + a + " then " + b + " else " + c + "}";
    }

    [[cookcc::rule (stmt, "X")]]
    std::string stmt (std::string a) { return a; }
};
