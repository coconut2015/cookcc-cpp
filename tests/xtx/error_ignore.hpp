// The ignore list names a token that is not in the token enum.

class Ignore
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        A,
        SPACE
    };

    [[cookcc::rule (s, "A")]]
    [[cookcc::ignore (list = "SPACE COMMENT")]]
    void s ();
};
