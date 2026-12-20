// Bad arguments: each tag has one mistake.

class Arguments
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        A,
        B
    };

    [[cookcc::lex (token = A)]]
    void missingPattern ();

    [[cookcc::lex ("a", A, "INITIAL", false, 5)]]
    void tooManyArguments ();

    [[cookcc::lex ("b", token = A, token = B)]]
    void twice ();

    [[cookcc::lex (pattern = "c", A)]]
    void positionalAfterNamed ();

    [[cookcc::lex (A)]]
    void patternNotAString ();

    [[cookcc::lex ("d", nocase = 1)]]
    void notABoolean ();

    [[cookcc::lex ("")]]
    void emptyPattern ();

    [[cookcc::lex ("e", tokn = A)]]
    void unknownArgument ();

    [[cookcc::lex (L"f")]]
    void wideString ();

    [[cookcc::lex ("g\q")]]
    void badEscape ();

    [[cookcc::lex ("h", state = "ONE 2")]]
    void badState ();

    [[cookcc::rule (s, "A B", args = (1, x))]]
    void notANumber (int a, int b);

    [[cookcc::rule ("not a name", "A")]]
    void badLhs ();

    [[cookcc::rule (s, "A", precedence = $)]]
    void eofPrecedence ();

    [[cookcc::shortcut (digit)]]
    void shortcutWithoutPattern ();

    [[cookcc::ignore ()]]
    void emptyIgnore ();

    [[cookcc::rule (s, "A",)]]
    void emptyArgument ();
};
