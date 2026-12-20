// CookCC's tests/java/parser/error/error3: skips to the next ';', and reports errors itself.

#include "error3_parser.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = Error3Parser, output = "error3_parser.hpp", start = program)]]
Error3 : public Error3Parser<Error3>
{
public:
    enum class [[cookcc::tokens]]
    Token { IDENTIFIER };

    [[cookcc::lex ("[a-zA-Z_][a-zA-Z_0-9]*", token = IDENTIFIER)]]
    std::string identifier () { return std::string (yyText ()); }

    [[cookcc::lex ("[();]")]]
    int punctuation () { return yyText ()[0]; }

    [[cookcc::lex (R"p("//"[^\n]*)p")]]
    [[cookcc::lex (R"([ \t\r\n])")]]
    [[cookcc::lex (".")]]
    void skipText () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "stmt_list")]]
    [[cookcc::rule (stmt_list, "stmt_list stmt")]]
    [[cookcc::rule (stmt_list, "")]]
    [[cookcc::rule (stmt, "';'")]]
    void skip () {}

    [[cookcc::rule (stmt, "function ';'", args = 1)]]
    void make (const std::string& name) { std::cout << "making " << name << "\n"; }

    [[cookcc::rule (stmt, "error ';'")]]
    void restart ()
    {
        std::cout << "try to find ';' to restart\n";
        yyClearError ();
    }

    bool yyParseError (int)
    {
        std::cout << "Custom error function\n";
        return false;
    }

    [[cookcc::rule (function, "IDENTIFIER '(' ')'", args = 1)]]
    std::string call (std::string name) { return name + "()"; }

    [[cookcc::rule (function, "IDENTIFIER '(' expr ')'", args = (1, 3))]]
    std::string call (std::string name, std::string arg) { return name + "(" + arg + ")"; }

    [[cookcc::rule (expr, "IDENTIFIER")]]
    [[cookcc::rule (expr, "function")]]
    std::string same (std::string value) { return value; }
};
