// CookCC's error in a shortcut's pattern, reported where a pattern names the shortcut.

class Shortcut
{
public:
    [[cookcc::shortcut (bad, "[ab")]]
    [[cookcc::lex ("x{bad}")]]
    void word ();
};
