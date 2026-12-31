// CookCC counts UTF-16 code units in its messages, and the column here counts bytes.

class [[cookcc::option (utf8 = true)]]
Utf8Position
{
public:
    [[cookcc::lex ("é中😀)a")]]
    void unopened ();
};
