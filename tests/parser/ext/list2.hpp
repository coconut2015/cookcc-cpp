// CookCC's tests/java/parser/ext/list2.

#include "list2_parser.hpp"
#include "show.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = List2Parser, output = "list2_parser.hpp",
                        start = program)]] List2 : public List2Parser<List2>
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

    [[cookcc::rule (stmt, "A ( B A )+")]]
    void stmt (const std::string& a, ASTNode b)
    {
        std::cout << "@1 = " << a << "\n";
        std::cout << "@2 = " << show (b) << "\n";
    }
};
