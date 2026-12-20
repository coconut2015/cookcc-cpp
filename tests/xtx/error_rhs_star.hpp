// A symbol with no production, used inside t*, is shown at the rule that uses it.

class RhsStar
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        A
    };

    [[cookcc::rule (s, "A")]]
    void s ();

    [[cookcc::rule (s, "s missing*")]]
    void star ();
};
