// args: --dump-xcc
// The .xcc written for CookCC: XML and pattern escapes, states, nocase, options, precedence by a
// character token, and the ignore list.

class [[cookcc::option (lexer_table = full, parser_table = ecs, line_mode = true,
                        warn_backup = true, start = list)]]
Xcc
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        WORD, SPACE,
        LT [[cookcc::left]], AMP,
        NEG [[cookcc::right]]
    };

    [[cookcc::shortcut (ws, "[ \t\r\n\v]")]]
    [[cookcc::lex ("{ws}+", token = SPACE)]]
    void space ();

    [[cookcc::lex (R"(<|&lt;)", token = LT, state = "A,B")]]
    [[cookcc::lex ("&", token = AMP, nocase = true)]]
    void op ();

    [[cookcc::lex ("\"[^\"]*\"", token = WORD)]]
    int quoted ();

    [[cookcc::rule (list, "item*")]]
    [[cookcc::ignore (list = "SPACE")]]
    void list ();

    [[cookcc::rule (item, "WORD LT WORD")]]
    [[cookcc::rule (item, "'-' WORD", precedence = '-')]]
    [[cookcc::rule (item, "WORD AMP WORD | WORD", precedence = NEG)]]
    void item ();
};
