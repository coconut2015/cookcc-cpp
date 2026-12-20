// Tags outside a grammar class's member declarations.

namespace calc
{
    class Outside
    {
    public:
        [[cookcc::lex ("a")]]
        void declared ();
    };

    // on the out-of-line definition instead of the declaration
    [[cookcc::lex ("b")]]
    void Outside::declared () {}

    [[cookcc::lex ("c")]]
    void freeFunction ();

    enum class [[cookcc::tokens]]
    FreeToken
    {
        X [[cookcc::left]]
    };

    class [[cookcc::option]] Forward;
}
