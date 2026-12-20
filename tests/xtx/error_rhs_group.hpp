// A symbol with no production, used inside (A t)*, is shown at the rule that uses it.

class RhsGroup
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        A
    };

    [[cookcc::rule (s, "A")]]
    void s ();

    [[cookcc::rule (s, "s (A missing)*")]]
    void group ();
};
