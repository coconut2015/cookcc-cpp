// A header whose name holds "--", which cannot appear in an XML comment of the .xcc.

class Dashes
{
public:
    [[cookcc::lex ("a")]]
    void a ();

    [[cookcc::lex (R"(.|\n)")]]
    void other ();
};
