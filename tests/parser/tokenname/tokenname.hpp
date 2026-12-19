// CookCC's tests/java/parser/tokenname: names of tokens in syntax error messages. The grammar there
// names '+' "plus"; a C++ enum cannot hold '+', so it is the token ADD here, and '-' is SUB. The
// expected tokens are in the order of their numbers, so in tokenname.output these two come after ';'
// and the other names; that is the only difference from the Java output.

#include "tokenname_parser.hpp"

class [[cookcc::option (base = TokenNameParser, output = "tokenname_parser.hpp",
                        start = program)]] TokenName
    : public TokenNameParser<TokenName>
{
public:
    enum class [[cookcc::tokens]] Token
    {
        INTEGER [[cookcc::token_name ("number")]],
        REAL [[cookcc::token_name ("number")]],
        VARIABLE [[cookcc::token_name ("variable \"name\"")]],
        ASSIGN [[cookcc::token_name ("':='")]],
        IF,
        ADD [[cookcc::left, cookcc::token_name ("plus")]],
        SUB [[cookcc::token_name ("'-'")]]
    };

    [[cookcc::lex ("[0-9]+", token = INTEGER)]]
    [[cookcc::lex ("[0-9]+[.][0-9]+", token = REAL)]]
    [[cookcc::lex ("[a-z]+", token = VARIABLE)]]
    [[cookcc::lex ("':='", token = ASSIGN)]]
    [[cookcc::lex ("IF", token = IF)]]
    [[cookcc::lex ("'+'", token = ADD)]]
    [[cookcc::lex ("'-'", token = SUB)]]
    [[cookcc::lex (R"([ \t\n]+)")]]
    [[cookcc::lex ("<<EOF>>", token = $)]]
    void text () {}

    [[cookcc::lex ("'#'")]]
    int unknown () { return 100000; }

    [[cookcc::lex (".")]]
    int character () { return yyText ()[0]; }

    [[cookcc::rule (program, "")]]
    [[cookcc::rule (program, "program stmt ';'")]]
    [[cookcc::rule (program, "program error ';'")]]
    [[cookcc::rule (stmt, "VARIABLE ASSIGN expr")]]
    [[cookcc::rule (stmt, "IF expr stmt")]]
    [[cookcc::rule (expr, "INTEGER")]]
    [[cookcc::rule (expr, "REAL")]]
    [[cookcc::rule (expr, "VARIABLE")]]
    [[cookcc::rule (expr, "expr ADD expr")]]
    [[cookcc::rule (expr, "expr SUB expr")]]
    void nothing () {}
};
