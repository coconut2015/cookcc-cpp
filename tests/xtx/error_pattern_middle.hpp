// CookCC's error in the middle of a pattern, in a raw string.

class PatternMiddle
{
public:
    [[cookcc::lex (R"(ab)cd)")]]
    void word ();
};
