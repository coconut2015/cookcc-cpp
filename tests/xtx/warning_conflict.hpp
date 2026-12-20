// Conflicts are warnings at the rules they are about; their text names the rules by C++ place.

class Conflict
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        NUMBER
    };

    [[cookcc::rule (expr, "expr '+' expr", args = (1, 3))]]
    long add (long a, long b);

    [[cookcc::rule (expr, "NUMBER")]]
    long number (long n);
};
