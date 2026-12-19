// CookCC's tests/java/parser/ext/optional2.

#include "optional2_parser.hpp"
#include "show.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = Optional2Parser, output = "optional2_parser.hpp",
                        start = program)]] Optional2 : public Optional2Parser<Optional2>
{
public:
    enum class [[cookcc::tokens]] Token { A, B, C, D };

    [[cookcc::lex ("a", token = A)]]
    std::string a () { return "A"; }

    [[cookcc::lex ("b", token = B)]]
    std::string b () { return "B"; }

    [[cookcc::lex ("c", token = C)]]
    std::string c () { return "C"; }

    [[cookcc::lex ("d", token = D)]]
    std::string d () { return "D"; }

    [[cookcc::lex (R"(.|\n)")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "stmt_list")]]
    [[cookcc::rule (stmt_list, "stmt C")]]
    [[cookcc::rule (stmt_list, "stmt_list stmt C")]]
    void skip () {}

    [[cookcc::rule (stmt, "A B? D?", args = (2, 3))]]
    void stmt (const YYValue& b, YYValue d)
    {
        // without std::visit: a value is a string or nothing
        std::cout << "statement: " << (b.empty () ? "null" : std::get<std::string> (b)) << ", "
                  << (std::get_if<std::string> (&d) ? *std::get_if<std::string> (&d) : "null")
                  << "\n";
    }
};
