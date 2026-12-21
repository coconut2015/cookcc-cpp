// A state whose patterns do not cover every character is a warning, at the class: CookCC adds a
// default rule that copies the other characters to the output.

class Incomplete
{
public:
    [[cookcc::lex ("[a-z]+")]]
    void word ();

    [[cookcc::lex ("[ \t\n]+")]]
    void space ();
};
