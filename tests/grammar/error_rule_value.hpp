// value = is for a rule's action that returns int.

#include <string>

using Number = int;

class RuleValue
{
public:
    [[cookcc::rule (s, "A", value = false)]]
    void nothing ();

    [[cookcc::rule (s, "B", value = false)]]
    std::string text ();

    // also when it says what happens anyway
    [[cookcc::rule (s, "C", value = true)]]
    long number ();

    [[cookcc::rule (s, "D", value = 0)]]
    int zero ();

    // both mistakes are reported
    [[cookcc::rule (s, "D", args = 2, value = false)]]
    long both (int a);

    [[cookcc::lex ("e", value = false)]]
    int lexer ();

    // these are right
    [[cookcc::rule (s, "F", value = false)]]
    [[cookcc::rule (s, "G", value = true)]]
    int right ();

    [[cookcc::rule (s, "H", value = false)]]
    Number alias ();
};
