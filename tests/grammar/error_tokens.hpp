// Token names that are not tokens, two token enums, and precedence tags off the token enum.

class Tokens
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        A [[cookcc::left]] [[cookcc::right]],
        B
    };

    enum class [[cookcc::tokens]]
    Other
    {
        C
    };

    enum class Plain
    {
        D [[cookcc::left]]
    };

    [[cookcc::lex ("a", token = INTEGER)]]
    void unknownToken ();

    [[cookcc::lex ("b", token = '+')]]
    void charToken ();

    [[cookcc::lex ("c", token = error)]]
    void errorToken ();

    [[cookcc::rule (s, "A", precedence = UMINUS)]]
    void unknownPrecedence ();
};
