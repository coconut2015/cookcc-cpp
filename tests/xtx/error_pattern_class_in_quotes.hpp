// A class escape in quotes, where only single characters are possible.

class PatternClassInQuotes
{
public:
    [[cookcc::lex (R"(ab"\d")")]]
    void word ();
};
