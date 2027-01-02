// CookCC's ErrorRecoveryTest: rules with only "error" leave the token that caused the error. If the
// parser comes back to the same place with it, the token is skipped, or the parser would repeat the
// same steps forever. The first char of each input picks the grammar; the others are the tokens.

#include "recovery_parser.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = RecoveryParser, output = "recovery_parser.hpp", start = start)]]
Recovery : public RecoveryParser<Recovery>
{
public:
    [[cookcc::lex (".")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    [[cookcc::rule (start, "'A' only")]]
    [[cookcc::rule (start, "'B' ends")]]
    [[cookcc::rule (start, "'C' next")]]
    [[cookcc::rule (start, "'D' both")]]
    [[cookcc::rule (start, "'E' right")]]
    [[cookcc::rule (start, "'F' list")]]
    [[cookcc::rule (start, "'G' outer")]]
    void start () {}

    // testErrorOnly
    [[cookcc::rule (only, "'a' 'b'")]]
    void only () { add ("ab"); }

    [[cookcc::rule (only, "error")]]
    void onlyBad () { add ("bad"); }

    // testEndOfInput: the end of the input cannot be skipped
    [[cookcc::rule (ends, "first 'y'")]]
    void ends () { add ("prog"); }

    [[cookcc::rule (first, "'x'")]]
    void first () { add ("x"); }

    [[cookcc::rule (first, "error")]]
    void firstBad () { add ("bad"); }

    // testNextRule: the next rule can recover at the same token
    [[cookcc::rule (next, "one two")]]
    [[cookcc::rule (both, "one three")]]
    void next () { add ("prog"); }

    [[cookcc::rule (one, "'1'")]]
    void one () { add ("1"); }

    [[cookcc::rule (one, "error")]]
    void oneBad () { add ("bad a"); }

    [[cookcc::rule (two, "'2'")]]
    [[cookcc::rule (three, "'2'")]]
    void two () { add ("2"); }

    [[cookcc::rule (two, "error 'x'")]]
    [[cookcc::rule (three, "error")]]
    void twoBad () { add ("bad b"); }

    // testRightList: the number of states grows with each error, and not forever
    [[cookcc::rule (right, "item right")]]
    void right () {}

    [[cookcc::rule (right, "item '.'")]]
    void rightEnd () { add ("end"); }

    [[cookcc::rule (item, "'a'")]]
    void item () { add ("a"); }

    [[cookcc::rule (item, "error")]]
    void itemBad () { add ("bad"); }

    // testList
    [[cookcc::rule (list, "")]]
    [[cookcc::rule (list, "list element")]]
    void list () {}

    [[cookcc::rule (element, "'a' ';'")]]
    void element () { add ("a"); }

    [[cookcc::rule (element, "error")]]
    void elementBad () { add ("bad"); }

    // testOuterRule: an error at the same token in a rule further out is another place
    [[cookcc::rule (outer, "'[' inner ']'")]]
    void outer () { add ("list"); }

    [[cookcc::rule (outer, "error 'x'")]]
    void outerBad () { add ("outer"); }

    [[cookcc::rule (inner, "'n' 'm'")]]
    void inner () { add ("nm"); }

    [[cookcc::rule (inner, "'n' error")]]
    void innerBad () { add ("inner"); }

    bool yyParseError (int token)
    {
        add (std::string ("error ") + (token == 0 ? '$' : static_cast<char> (token)));
        if (++m_errors > 20)
        {
            throw std::runtime_error ("the parser repeats the same steps");
        }
        return false;
    }

    static int testMain (int, char**)
    {
        // with the same parser: yyReset () forgets the token that was an error
        Recovery parser;
        for (const char* input :
             {"Aab", "Ab", "Abb", "Aa", "A", "Bxy", "Bzy", "B", "Bxx", "C12", "Cx", "Cyx", "C", "D",
              "Eaa.", "Eb.", "E", "Fa;a;", "Faa;", "F;a;", "Fa;b", "G[nm]", "G[n]", "G[nx",
              "G[nyzx", "G[ny"})
        {
            parser.yyReset ();
            parser.yySetInput (std::string_view (input));
            parser.m_errors = 0;
            std::cout << input << ":";
            try
            {
                int result = parser.yyParse ();
                std::cout << " -> " << result << "\n";
            }
            catch (const std::runtime_error& ex)
            {
                std::cout << " -> " << ex.what () << "\n";
            }
        }
        return 0;
    }

private:
    void add (const std::string& text) { std::cout << " [" << text << "]"; }

    int m_errors = 0;
};
