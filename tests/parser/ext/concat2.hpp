// CookCC's tests/java/parser/ext/concat2.

#include "concat2_parser.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = Concat2Parser, output = "concat2_parser.hpp", start = program)]]
Concat2 : public Concat2Parser<Concat2>
{
public:
    enum class [[cookcc::tokens]]
    Token { A, B };

    [[cookcc::lex ("a", token = A)]]
    std::string a () { return "A"; }

    [[cookcc::lex ("b", token = B)]]
    std::string b () { return "B"; }

    [[cookcc::lex (R"(.|\n)")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "stmt_list")]]
    [[cookcc::rule (stmt_list, "stmt")]]
    [[cookcc::rule (stmt_list, "stmt_list stmt")]]
    void skip () {}

    // the parentheses group nothing: the rule is A B A, with three values
    [[cookcc::rule (stmt, "A ( B ) A")]]
    void stmt (const std::string& first, const std::string& second, const std::string& third)
    {
        std::cout << "@1 = " << first << "\n";
        std::cout << "@2 = " << second << "\n";
        std::cout << "@3 = " << third << "\n";
    }
};
