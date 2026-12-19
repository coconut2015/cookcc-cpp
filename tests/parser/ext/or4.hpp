// CookCC's tests/java/parser/ext/or4.

#include "or4_parser.hpp"
#include "show.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = Or4Parser, output = "or4_parser.hpp",
                        start = program)]] Or4 : public Or4Parser<Or4>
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

    [[cookcc::rule (stmt, "A ((( B C | C )))")]]
    void stmt (const std::string& a, YYValue b)
    {
        std::cout << "@1 = " << a << "\n";
        std::cout << "@2 = " << std::visit ([] (const auto& v) { return show (v); }, b) << "\n";
    }
};
