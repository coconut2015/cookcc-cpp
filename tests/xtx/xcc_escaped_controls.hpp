// args: --dump-xcc
// A control character after an odd number of backslashes is already escaped: "\\\t" is a
// backslash and a tab in C++, and a tab as a pattern, so the .xcc gets \t, not \\t. After an even
// number of backslashes the backslashes stay as they are.

class EscapedControls
{
public:
    [[cookcc::lex ("a\\\tb")]]
    void tab ();

    [[cookcc::lex ("[^\\\n]+")]]
    void notNewLine ();

    [[cookcc::lex ("c\\\x01")]]
    void control ();

    [[cookcc::lex ("d\\\\\te")]]
    void backslashThenTab ();
};
