// A nonassoc level at the start of the token enum: CookCC gives a first group like this no
// precedence, but "a < b < c" has to be a syntax error, and + has to bind tighter.

#include "firstlevel_parser.hpp"

#include <iostream>
#include <string>
#include <string_view>

class [[cookcc::option (base = FirstLevelParser, output = "firstlevel_parser.hpp")]]
FirstLevel : public FirstLevelParser<FirstLevel>
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        LT [[cookcc::nonassoc]], GT,
        ADD [[cookcc::left]],
        X [[cookcc::group]]
    };

    [[cookcc::lex ("[a-z]", token = X)]]
    std::string x () { return std::string (yyText ()); }

    [[cookcc::lex ("<", token = LT)]]
    [[cookcc::lex (">", token = GT)]]
    [[cookcc::lex ("'+'", token = ADD)]]
    void op () {}

    [[cookcc::lex (R"(.|\n)")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "expr")]]
    void print (const std::string& e) { std::cout << e << "\n"; }

    [[cookcc::rule (expr, "expr LT expr", args = (1, 3))]]
    [[cookcc::rule (expr, "expr GT expr", args = (1, 3))]]
    std::string compare (std::string a, std::string b) { return "(" + a + " ? " + b + ")"; }

    [[cookcc::rule (expr, "expr ADD expr", args = (1, 3))]]
    std::string add (std::string a, std::string b) { return "(" + a + " + " + b + ")"; }

    [[cookcc::rule (expr, "X")]]
    std::string expr (std::string a) { return a; }

    static int
    testMain (int, char**)
    {
        for (std::string_view text : {"a < b", "a + b < c + d", "a < b < c", "a < b > c", "a + b + c"})
        {
            FirstLevel parser;
            parser.yySetInput (text);
            const int result = parser.yyParse ();
            std::cout << "= " << result << "\n";
        }
        return 0;
    }
};

#define GRAMMAR_HAS_MAIN
