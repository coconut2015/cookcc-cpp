// CookCC's tests/java/parser/ext/concat2.

#include "concat2_parser.hpp"
#include "show.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = Concat2Parser, output = "concat2_parser.hpp",
                        start = program)]] Concat2 : public Concat2Parser<Concat2>
{
public:
    enum class [[cookcc::tokens]] Token { A, B };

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

    [[cookcc::rule (stmt, "A ( B ) A", args = (1, 2))]]
    void stmt (const std::string& a, ASTNode&& b)
    {
        std::cout << "@1 = " << a << "\n";
        std::cout << "@2 = " << show (b) << "\n";
    }
};
