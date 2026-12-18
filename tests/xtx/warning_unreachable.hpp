// A pattern that can never match is a warning: the tables are still made.

class Unreachable
{
public:
    [[cookcc::lex ("[a-z]+")]]
    void word ();

    [[cookcc::lex ("if")]]
    void keyword ();

    [[cookcc::lex (R"(.|\n)")]]
    void other ();
};
