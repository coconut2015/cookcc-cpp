// One file holds one grammar class.

class First
{
public:
    [[cookcc::lex ("a")]]
    void a ();
};

class Second
{
public:
    [[cookcc::lex ("b")]]
    void b ();
};
