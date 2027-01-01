// Half of a surrogate pair is not a character in UTF-8.

class [[cookcc::option (utf8 = true)]]
Utf8Surrogate
{
public:
    [[cookcc::lex (R"(\ud800)")]]
    void half ();
};
