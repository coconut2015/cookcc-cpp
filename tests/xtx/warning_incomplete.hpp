// A state whose patterns do not cover every character is a warning, at the class: CookCC adds a
// default rule that copies the other characters to the output. A state without an <<EOF>> pattern
// is a second warning. This state has neither.

class Incomplete
{
public:
    [[cookcc::lex ("[a-z]+")]]
    void word ();

    [[cookcc::lex ("[ \t\n]+")]]
    void space ();
};
