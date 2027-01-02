// The tag group: a later level is like nonassoc, and the first one has no precedence, so the
// conflict on SUB is a shift.

#include "groups_parser.hpp"

#include <iostream>
#include <string>
#include <string_view>

class [[cookcc::option (base = GroupsParser, output = "groups_parser.hpp")]]
Groups : public GroupsParser<Groups>
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        SUB [[cookcc::group]], X,
        LT [[cookcc::group]]
    };

    [[cookcc::lex ("[a-z]", token = X)]]
    std::string x () { return std::string (yyText ()); }

    [[cookcc::lex ("-", token = SUB)]]
    [[cookcc::lex ("<", token = LT)]]
    void op () {}

    [[cookcc::lex (R"(.|\n)")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "expr")]]
    void print (const std::string& e) { std::cout << e << "\n"; }

    [[cookcc::rule (expr, "expr SUB expr", args = (1, 3))]]
    std::string subtract (std::string a, std::string b) { return "(" + a + " - " + b + ")"; }

    [[cookcc::rule (expr, "expr LT expr", args = (1, 3))]]
    std::string less (std::string a, std::string b) { return "(" + a + " < " + b + ")"; }

    [[cookcc::rule (expr, "X")]]
    std::string expr (std::string a) { return a; }

    static int
    testMain (int, char**)
    {
        for (std::string_view text : {"a - b - c", "a < b", "a < b < c"})
        {
            Groups parser;
            parser.yySetInput (text);
            const int result = parser.yyParse ();
            std::cout << "= " << result << "\n";
        }
        return 0;
    }
};

#define GRAMMAR_HAS_MAIN
