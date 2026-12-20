// Every place a tag can be written (SPIKES.md, spike 1): all of these must be read.

namespace calc
{
    class Placement
    {
    public:
        enum class [[cookcc::tokens]]
        Token
        {
            A, B,
            C [[cookcc::left]] = 5,
            D,
            E [[cookcc::right]],
            F [[cookcc::nonassoc]] = 10
        };

        // two tags in one group
        [[cookcc::lex ("a", token = A), cookcc::lex ("b", token = B)]]
        void twoInOneGroup ();

        // the C++17 using prefix
        [[using cookcc: lex ("c", token = C), lex ("d", token = D)]]
        void usingPrefix ();

        // other attributes around the tags
        [[nodiscard]] [[cookcc::lex ("e", token = E)]]
        int withNodiscard ();

        [[nodiscard, cookcc::lex ("f", token = F)]]
        int mixedGroup ();

        // comments between the tag and the method
        [[cookcc::lex ("g")]]
        // a comment
        /* another one */
        void commentsBetween ();

        // after the method name
        void afterName [[cookcc::lex ("h")]] ();

        [[cookcc::lex ("i")]]
        static void staticMethod ();

        [[cookcc::lex ("j")]]
        virtual void virtualMethod ();

        // two declarations on one line
        [[cookcc::rule (s, "A")]] void first (); [[cookcc::rule (s, "B")]] void second ();

        // the tag on its own line, the method far below
        [[cookcc::rule (s, "C")]]


        void farBelow ();

    private:
        [[cookcc::rule (s, "D")]]
        void afterAccessSpecifier ();
    };
}
