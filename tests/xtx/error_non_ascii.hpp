// A byte lexer cannot match a character outside ASCII as one character yet.

class NonAscii
{
public:
    [[cookcc::lex ("caf\u00e9|naïve")]]
    void word ();
};
