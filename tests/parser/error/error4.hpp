// CookCC's tests/java/parser/error/error4: token numbers that the grammar does not know.

#include "error4_parser.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = Error4Parser, output = "error4_parser.hpp", start = program)]]
Error4 : public Error4Parser<Error4>
{
public:
    enum class [[cookcc::tokens]]
    Token { IDENTIFIER };

    [[cookcc::lex ("[a-zA-Z_][a-zA-Z_0-9]*", token = IDENTIFIER)]]
    std::string identifier () { return std::string (yyText ()); }

    [[cookcc::lex (";")]]
    int semicolon () { return ';'; }

    [[cookcc::lex ("#")]]
    int large () { return 100000; }

    [[cookcc::lex ("~")]]
    int negative () { return -1; }

    [[cookcc::lex (R"([ \t\r\n])")]]
    [[cookcc::lex (".")]]
    void skipText () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "stmt_list")]]
    [[cookcc::rule (stmt_list, "stmt_list stmt")]]
    [[cookcc::rule (stmt_list, "")]]
    void skip () {}

    [[cookcc::rule (stmt, "IDENTIFIER ';'", args = 1)]]
    void statement (const std::string& name) { std::cout << "statement " << name << "\n"; }

    [[cookcc::rule (stmt, "error ';'")]]
    void bad () { std::cout << "skipped a bad statement\n"; }

    bool yyParseError (int token)
    {
        std::cout << "unknown token " << token << ", unhandled = "
                  << (yyIsUnhandledTerminal (token) ? "true" : "false") << "\n";
        return false;
    }
};
