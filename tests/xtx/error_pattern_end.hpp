// CookCC's error at the end of a pattern: shown at the closing quote.

class PatternEnd
{
public:
    [[cookcc::lex ("(ab")]]
    void word ();
};
