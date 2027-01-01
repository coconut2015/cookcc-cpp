// The option utf8: the patterns keep their characters in the .xcc, and CookCC matches their bytes.

class [[cookcc::option (utf8 = true, lexer_table = "ecs")]]
Utf8
{
public:
    [[cookcc::shortcut (accent, "[à-ÿ]")]]
    [[cookcc::lex ("caf\u00e9|naïve")]]
    void word ();

    [[cookcc::lex ("😀/{accent}")]]
    void face ();

    [[cookcc::lex ("<<EOF>>")]]
    int eof ();
};
