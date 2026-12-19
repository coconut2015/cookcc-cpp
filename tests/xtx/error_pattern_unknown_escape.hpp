// A backslash before a letter without a meaning. In an ordinary string, where \\ is one character of
// the pattern.

class PatternUnknownEscape
{
public:
    [[cookcc::lex ("ab\\p+")]]
    void word ();
};
