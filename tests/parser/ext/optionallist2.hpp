// CookCC's tests/java/parser/ext/optionallist2.

#include "optionallist2_parser.hpp"
#include "show.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = OptionalList2Parser, output = "optionallist2_parser.hpp",
                        start = program)]]
OptionalList2 : public OptionalList2Parser<OptionalList2>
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

    [[cookcc::rule (stmt, "A (B)*", args = 2)]]
    void stmt (ASTListNode b) { std::cout << "statement: " << show (b) << "\n"; }
};
