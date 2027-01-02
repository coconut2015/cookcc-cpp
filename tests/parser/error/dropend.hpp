// CookCC's ErrorRecoveryTest.testDropEndOfInput and testDropInParseError: yyPopLookahead () drops
// the token that is an error, also in yyParseError (), but never the end of the input. The first
// char of each input picks the grammar; the others are the tokens.

#include "dropend_parser.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = DropEndParser, output = "dropend_parser.hpp", start = start)]]
DropEnd : public DropEndParser<DropEnd>
{
public:
    [[cookcc::lex (".")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    [[cookcc::rule (start, "'A' prog")]]
    [[cookcc::rule (start, "'B' list")]]
    [[cookcc::rule (start, "'C' prog")]]
    void start () {}

    // A: the action drops the token. C: yyParseError () does.
    [[cookcc::rule (prog, "item 'y'")]]
    void prog () { add ("prog"); }

    [[cookcc::rule (item, "'x'")]]
    void item () { add ("x"); }

    [[cookcc::rule (item, "error")]]
    void itemBad ()
    {
        add ("bad");
        if (m_grammar == 'A')
        {
            yyPopLookahead ();
        }
    }

    // B: the end of the input can still be what comes after the error
    [[cookcc::rule (list, "")]]
    void listStart () {}

    [[cookcc::rule (list, "list 'a' ';'")]]
    void listItem () { add ("a"); }

    [[cookcc::rule (list, "list error")]]
    void listBad ()
    {
        add ("bad " + std::to_string (yyPeekLookahead ().token));
        yyPopLookahead ();
    }

    bool yyParseError (int token)
    {
        add (std::string ("error ") + (token == 0 ? '$' : static_cast<char> (token)));
        if (m_grammar == 'C')
        {
            yyPopLookahead ();
        }
        if (++m_errors > 20)
        {
            throw std::runtime_error ("the parser repeats the same steps");
        }
        return false;
    }

    static int testMain (int, char**)
    {
        for (const char* input : {"Axy", "Azy", "Azzy", "Az", "A", "Ax", "Ba;a", "Ba;;a;", "Cxy",
                                  "Czy", "Czzy", "Cz", "C"})
        {
            DropEnd parser;
            parser.m_grammar = input[0];
            parser.yySetInput (std::string_view (input));
            std::cout << input << ":";
            try
            {
                int result = parser.yyParse ();
                std::cout << " -> " << result << "\n";
            }
            catch (const std::exception& ex)
            {
                std::cout << " -> " << ex.what () << "\n";
            }
        }
        return 0;
    }

private:
    void add (const std::string& text) { std::cout << " [" << text << "]"; }

    char m_grammar = 0;
    int m_errors = 0;
};
