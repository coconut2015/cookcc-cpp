// The parser uses the places of its symbols again. Nothing of the symbol before may be left in
// them: no value, no captured tokens, and a dropped value is destroyed at once. A new value is
// constructed, and not assigned to the old one. Not from CookCC:
// places.output was worked out by hand.

#include "places_parser.hpp"

#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

// a move-only value that counts the texts that are still there
struct Counted
{
    explicit Counted (std::string t) : text (std::move (t)) { ++live; }
    Counted (Counted&& other) noexcept : text (std::move (other.text)), owner (other.owner)
    {
        other.owner = false;
    }
    Counted& operator= (Counted&& other) noexcept
    {
        ++assigned;
        std::swap (text, other.text);
        std::swap (owner, other.owner);
        return *this;
    }
    ~Counted () { live -= owner ? 1 : 0; }

    std::string text;
    bool owner = true;
    static inline int live = 0;
    static inline int assigned = 0;
};

class
[[cookcc::option (base = PlacesParser, output = "places_parser.hpp", start = all)]]
Places : public PlacesParser<Places>
{
public:
    enum class [[cookcc::tokens]]
    Token { COMMENT, WORD };

    [[cookcc::ignore (list = "COMMENT", capture = "COMMENT")]]
    [[cookcc::lex ("#", token = COMMENT)]]
    void comment () {}

    [[cookcc::lex ("[a-z]+", token = WORD)]]
    Counted word () { return Counted (std::string (yyText ())); }

    [[cookcc::lex ("[;,!]")]]
    int punctuation () { return yyText ()[0]; }

    [[cookcc::lex ("[ \n]+")]]
    void space () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (all, "")]]
    void all () {}

    [[cookcc::rule (all, "all line", args = 2)]]
    void all (const YYValue& line)
    {
        // no rule of line returns a value
        std::cout << "  line: " << (line.empty () ? "no value" : "a value") << ", captured "
                  << yyGetCapturedTerminals (2).size () << "\n";
    }

    // the first symbol has a value and captured tokens, and the nonterminal has none
    [[cookcc::rule (line, "WORD ';'", args = (1, 2))]]
    void line (const Counted& word, const YYValue& semicolon)
    {
        std::cout << word.text << ": captured " << yyGetCapturedTerminals (1).size () << " and "
                  << yyGetCapturedTerminals (2).size () << ", "
                  << (semicolon.empty () ? "no value" : "a value") << "\n";
    }

    [[cookcc::rule (line, "pair '!'", args = 1)]]
    void line (const Counted& pair) { std::cout << "pair " << pair.text << "\n"; }

    // the value of the last symbol takes the place of the first one
    [[cookcc::rule (pair, "WORD ',' WORD", args = (1, 3))]]
    Counted pair (const Counted& a, Counted b)
    {
        b.text = a.text + "+" + b.text;
        return b;
    }

    [[cookcc::rule (line, "error ';'", args = 1)]]
    void error (const YYValue& value)
    {
        std::cout << "error: " << (value.empty () ? "no value" : "a value") << ", captured "
                  << yyGetCapturedTerminals (1).size () << "\n";
        yyClearError ();
    }

    bool yyParseError (int)
    {
        if (drop)
        {
            int before = Counted::live;
            yyPopLookahead ();
            std::cout << "dropped " << before - Counted::live << "\n";
        }
        return false;
    }

    static int testMain (int, char**)
    {
        for (bool drop : {false, true})
        {
            {
                Places parser;
                parser.drop = drop;
                parser.yySetInput (std::string_view ("# # a # ; b ; c , d ! # e # f g ; h ;"));
                int result = parser.yyParse ();
                std::cout << "result " << result << "\n";
            }
            std::cout << "live " << Counted::live << ", assigned " << Counted::assigned << "\n";
        }
        return 0;
    }

    bool drop = false;
};
