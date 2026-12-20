// CookCC's tests/java/parser/ext/optionallist1.

#include "optionallist1_parser.hpp"
#include "show.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = OptionalList1Parser, output = "optionallist1_parser.hpp",
                        start = program)]]
OptionalList1 : public OptionalList1Parser<OptionalList1>
{
public:
    enum class [[cookcc::tokens]]
    Token { A, B, C };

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
    [[cookcc::rule (stmt_list, "stmt C")]]
    [[cookcc::rule (stmt_list, "stmt_list stmt C")]]
    void skip () {}

    [[cookcc::rule (stmt, "A B*", args = 2)]]
    void stmt (ASTListNode b) { std::cout << "statement: " << show (b) << "\n"; }
};
