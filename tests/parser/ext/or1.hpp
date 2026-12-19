// CookCC's tests/java/parser/ext/or1.

#include "or1_parser.hpp"
#include "show.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = Or1Parser, output = "or1_parser.hpp",
                        start = program)]] Or1 : public Or1Parser<Or1>
{
public:
    enum class [[cookcc::tokens]] Token { A, B, C };

    [[cookcc::lex ("a", token = A)]]
    std::string a () { return "A"; }

    [[cookcc::lex ("b", token = B)]]
    std::string b () { return "B"; }

    [[cookcc::lex ("c", token = C)]]
    std::string c () { return "C"; }

    [[cookcc::lex (R"(.|\n)")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "stmt_list")]]
    [[cookcc::rule (stmt_list, "stmt")]]
    [[cookcc::rule (stmt_list, "stmt_list stmt")]]
    void skip () {}

    [[cookcc::rule (stmt, "A ( B | C )")]]
    void stmt (const std::string& a, const std::string& b)
    {
        std::cout << "@1 = " << a << "\n";
        std::cout << "@2 = " << show (b) << "\n";
    }
};
