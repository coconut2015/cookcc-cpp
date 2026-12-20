// A rule's right hand side names a symbol that is neither a token nor a rule.

class Rhs
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        A
    };

    [[cookcc::rule (s, "A missing")]]
    void s ();
};
