// A grammar class needs at least one lex or rule tag.

class [[cookcc::option (lexer_table = "ecs")]]
Empty
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        A
    };
};
