// Tokens and buffers that end at each place of the scanning loop.

#include "places_lexer.hpp"
#include "run_places.hpp"

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = PlacesLexer, output = "places_lexer.hpp")]]
Places : public PlacesLexer<Places>
{
public:
    [[cookcc::lex ("[a-z]+")]]
    void name () { add ('n'); }

    // no char leads back to the same state, and it goes back over a letter with no digit
    [[cookcc::lex ("([A-Z][0-9])+")]]
    void pairs () { add ('p'); }

    [[cookcc::lex ("[#][^!]*")]]
    void text ()
    {
        add ('t');
        if (asked)
        {
            askedBefore = *asked;
        }
    }

    [[cookcc::lex (R"(.|\n)")]]
    void other () { add ('o'); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    static int testMain (int, char**) { return runPlaces<Places> (false); }

    std::string out;
    const int* asked = nullptr;
    int askedBefore = -1;

private:
    void add (char kind) { out += kind + std::to_string (yyLength ()) + " "; }
};
