// Unknown tags, unknown options and tags in the wrong place.

class [[cookcc::option (lexer_table = "ecs", unicode = true, colour = "red",
                         token_class = "T", rt = "r"),
         cookcc::lex ("x")]]
Names
{
public:
    enum class [[cookcc::tokens, cookcc::lex ("y")]]
    Token
    {
        A [[cookcc::left, cookcc::rule (s, "A")]],
        B [[cookcc::group]]
    };

    [[cookcc::lexx ("a")]]
    void misspelled ();

    [[cookcc::option (line_mode = true)]]
    [[cookcc::tokens]]
    [[cookcc::left]]
    [[cookcc::lex ("b")]]
    void wrongTags ();
};
