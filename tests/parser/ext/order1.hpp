// CookCC's tests/java/parser/ext/order1.

#include "order1_parser.hpp"
#include "show.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = Order1Parser, output = "order1_parser.hpp",
                        start = program)]] Order1 : public Order1Parser<Order1>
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

    [[cookcc::rule (stmt, "A B* C")]]
    void star (std::string a, ASTListNode b, std::string c)
    {
        std::cout << "star: " << a << " " << show (b) << " " << c << "\n";
    }

    [[cookcc::rule (stmt, "B (A C)? B")]]
    void optional (std::string a, YYValue b, std::string c)
    {
        std::cout << "optional: " << a << " " << std::visit ([] (const auto& v) { return show (v); }, b) << " " << c
                  << "\n";
    }

    [[cookcc::rule (stmt, "C pair")]]
    void pair (std::string a, std::string b) { std::cout << "pair: " << a << " " << b << "\n"; }

    [[cookcc::rule (pair, "A (B | C)")]]
    std::string dash (std::string a, std::string b) { return a + "-" + b; }

    [[cookcc::rule (pair, "B A")]]
    std::string plus (std::string a, std::string b) { return a + "+" + b; }
};
