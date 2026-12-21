// A state without an <<EOF>> pattern is in the warning that states do not cover all character sets,
// even though .|\n covers every character: the default rule of CookCC covers <<EOF>> too.

class NoEof
{
public:
    [[cookcc::lex (R"(.|\n)")]]
    void other ();
};
