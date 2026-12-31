// Tokens and buffers that end at each place of the scanning loop, in line mode, where a '\n' ends
// the token and the lexer does not ask for more.

#include "placesline_lexer.hpp"
#include "run_places.hpp"

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = PlacesLineLexer, output = "placesline_lexer.hpp", line_mode = true)]]
PlacesLine : public PlacesLineLexer<PlacesLine>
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

    static int testMain (int, char**) { return runPlaces<PlacesLine> (true); }

    std::string out;
    const int* asked = nullptr;
    int askedBefore = -1;

private:
    void add (char kind) { out += kind + std::to_string (yyLength ()) + " "; }
};
