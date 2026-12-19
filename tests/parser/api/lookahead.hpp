// yyPeekLookahead () and yyPopLookahead () after the lookahead is dropped. Not from CookCC:
// lookahead.output was checked by hand.

#include "lookahead_parser.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

class [[cookcc::option (base = LookaheadParser, output = "lookahead_parser.hpp",
                        start = program)]] Lookahead
    : public LookaheadParser<Lookahead>
{
public:
    enum class [[cookcc::tokens]] Token { WORD };

    [[cookcc::lex ("[a-z]+", token = WORD)]]
    std::string word () { return std::string (yyText ()); }

    [[cookcc::lex ("[ \n]+")]]
    void space () {}

    [[cookcc::lex (".")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "")]]
    void program () {}

    [[cookcc::rule (program, "program WORD", args = 2)]]
    void program (const std::string& word) { std::cout << "word " << word << "\n"; }

    [[cookcc::rule (program, "program error ';'")]]
    void error ()
    {
        std::cout << "dropping " << std::get<std::string> (yyPeekLookahead ().value) << "\n";
        yyPopLookahead ();
        tryCall ([this] { yyPeekLookahead (); });
        tryCall ([this] { yyPopLookahead (); });
        yyClearError ();
    }

private:
    template <class F>
    static void tryCall (F f)
    {
        try
        {
            f ();
            std::cout << "no exception\n";
        }
        catch (const std::logic_error& ex)
        {
            std::cout << "logic_error: " << ex.what () << "\n";
        }
    }
};
