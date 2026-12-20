// A calculator that goes through CookCC without errors: tokens with precedence, character tokens,
// a shortcut, lexer states, nocase, ignore and capture, %prec, and the extended grammar (*).

#include <string>

class [[cookcc::option (lexer_table = "compressed", parser_table = "ecs", start = program)]]
Calc
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        NUMBER, NAME, PRINT, SPACE, COMMENT,
        ADD [[cookcc::left]], SUB,
        MUL [[cookcc::left]], DIV,
        UMINUS [[cookcc::nonassoc]]
    };

    [[cookcc::shortcut (digit, "[0-9]")]]
    [[cookcc::lex ("{digit}+", token = NUMBER)]]
    long number ();

    [[cookcc::lex ("print", token = PRINT, nocase = true)]]
    void printKeyword ();

    [[cookcc::lex ("[a-z_][a-z_0-9]*", token = NAME)]]
    std::string name ();

    [[cookcc::lex ("[ \t\r\n]+", token = SPACE)]]
    void space ();

    [[cookcc::lex (R"(\/\*)")]]
    void startComment ();

    [[cookcc::lex (R"([^*]+|\*)", state = "COMMENT")]]
    void inComment ();

    [[cookcc::lex (R"(\*\/)", state = "COMMENT", token = COMMENT)]]
    std::string endComment ();

    [[cookcc::lex (R"([-+*/();=])")]]
    int punctuation ();

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof ();

    [[cookcc::rule (program, "stmt*")]]
    [[cookcc::ignore (list = "SPACE COMMENT", capture = "COMMENT")]]
    int program ();

    [[cookcc::rule (stmt, "PRINT expr ';'", args = 2)]]
    void print (long value);

    [[cookcc::rule (stmt, "NAME '=' expr ';'", args = (1, 3))]]
    void assign (const std::string& name, long value);

    [[cookcc::rule (expr, "expr ADD expr", args = (1, 3))]]
    [[cookcc::rule (expr, "expr SUB expr", args = (1, 3))]]
    [[cookcc::rule (expr, "expr MUL expr", args = (1, 3))]]
    [[cookcc::rule (expr, "expr DIV expr", args = (1, 3))]]
    long binary (long a, long b);

    [[cookcc::rule (expr, "SUB expr", precedence = UMINUS, args = 2)]]
    long negate (long a);

    [[cookcc::rule (expr, "'(' expr ')'", args = 2)]]
    [[cookcc::rule (expr, "NUMBER")]]
    long value (long a);

    [[cookcc::rule (expr, "NAME")]]
    long variable (const std::string& name);
};
