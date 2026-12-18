// token = and precedence = need a token enum.

class NoTokenEnum
{
public:
    enum class Token
    {
        A
    };

    [[cookcc::lex ("a", token = A)]]
    void lexA ();

    [[cookcc::rule (s, "A", precedence = A)]]
    void ruleA ();
};
