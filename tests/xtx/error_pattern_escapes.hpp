// Control characters in an ordinary string are written to CookCC as escapes (\t becomes two
// characters there); the error still shows at the C++ character. The pattern is in two pieces.

class PatternEscapes
{
public:
    [[cookcc::lex ("\t\t" "[ab")]]
    void word ();
};
