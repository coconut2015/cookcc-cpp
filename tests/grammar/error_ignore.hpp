class NoList
{
public:
    enum class [[cookcc::tokens]]
    Token { SPACE, COMMENT, WORD };

    [[cookcc::lex ("[ ]+", token = SPACE)]]
    [[cookcc::lex ("#.*", token = COMMENT)]]
    [[cookcc::lex ("[a-z]+", token = WORD)]]
    void token ();

    [[cookcc::ignore (capture = "COMMENT")]]
    [[cookcc::rule (words, "WORD+")]]
    void words ();
};
