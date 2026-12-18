// Tags written by macros cannot be read, and are reported (SPIKES.md, spike 3).

#define LEX(p) [[cookcc::lex (p)]]
#define TAGS LEX ("a") LEX ("b")
#define PATTERN "[0-9]+"
#define NODISCARD [[nodiscard]]

class Macros
{
public:
    LEX ("x")
    void viaMacro ();

    TAGS
    void nested ();

    [[cookcc::lex (PATTERN)]]
    void macroInArguments ();

    // a macro that writes no cookcc tag is fine
    NODISCARD [[cookcc::lex ("y")]]
    int unrelatedMacro ();
};
