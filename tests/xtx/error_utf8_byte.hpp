// With the option utf8, a pattern has to be UTF-8 itself. "\xE9" is a byte in C++, not a character.

class [[cookcc::option (utf8 = true)]]
Utf8Byte
{
public:
    [[cookcc::lex ("caf\xE9")]]
    void latin ();

    [[cookcc::lex ("é\xE4\xB8")]]
    void cutOff ();

    // these are characters
    [[cookcc::lex ("\xC3\xA9")]]
    [[cookcc::lex (R"(\xE9)")]]
    void accent ();
};
