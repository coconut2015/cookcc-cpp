// CookCC's error at the start of a pattern: a shortcut that does not exist.

class PatternStart
{
public:
    [[cookcc::lex ("{nosuch}+")]]
    void word ();
};
