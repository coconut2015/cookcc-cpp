// A state without an <<EOF>> pattern is a warning of its own, even though .|\n covers every
// character: the default rule of CookCC ends the input then.

class NoEof
{
public:
    [[cookcc::lex (R"(.|\n)")]]
    void other ();
};
