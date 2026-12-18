// A \" in an ordinary string is two characters in C++ and one in the pattern, where it starts a
// literal string that is never closed: the error at the end must still be at the closing quote.

class PatternQuote
{
public:
    [[cookcc::lex ("ab\"cd")]]
    void word ();
};
