// A state whose patterns do not cover every character, or that has no <<EOF>> pattern, is a
// warning, at the class: CookCC adds a default rule that copies the other characters to the output
// and ends at the end of the input. This state has neither.

class Incomplete
{
public:
    [[cookcc::lex ("[a-z]+")]]
    void word ();

    [[cookcc::lex ("[ \t\n]+")]]
    void space ();
};
