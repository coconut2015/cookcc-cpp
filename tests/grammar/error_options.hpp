// Option values, and a grammar with options but no lex or rule.

class [[cookcc::option (lexer_table = "huge", parser_table = full, line_mode = "yes", "ecs",
                         position = 1),
        cookcc::option (start = s)]]
Options
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        A
    };
};
