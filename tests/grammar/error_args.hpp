// args that do not fit the rule or the method.

#include <string>

class Args
{
public:
    [[cookcc::rule (s, "A B", args = 3)]]
    void outOfRange (int a);

    [[cookcc::rule (s, "A B", args = 0)]]
    void zero (int a);

    [[cookcc::rule (s, "A B", args = (1, 2))]]
    void tooFewParameters (int a);

    [[cookcc::rule (s, "A B", args = 1)]]
    void tooManyParameters (int a, int b);

    // without args, the parameters take the symbols in order, and there are only 2
    [[cookcc::rule (s, "A B")]]
    void defaultArgs (int a, int b, int c);

    // a group counts as one symbol
    [[cookcc::rule (s, "A (B C)* D", args = (1, 2, 3))]]
    void groups (int a, int b, int c);

    [[cookcc::rule (s, "A (B C)* D", args = 4)]]
    void pastGroup (int a);

    // with alternatives, the longest counts
    [[cookcc::rule (s, "A | B C", args = 2)]]
    void alternatives (int a);
};
