// args: --dump-xcc
// The .xcc of utf8.hpp.

class [[cookcc::option (utf8 = true, lexer_table = "ecs")]]
Utf8Xcc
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
