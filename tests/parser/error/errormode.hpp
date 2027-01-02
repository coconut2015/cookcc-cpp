// CookCC's ErrorRecoveryTest.testReduceBeforeError and testReduceBeforeErrorEnds: the parser
// reduces a rule before the error token, but then cannot shift it. That is not a second error. The
// first char of each input picks the grammar; the others are the tokens.

#include "errormode_parser.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = ErrorModeParser, output = "errormode_parser.hpp", start = start)]]
ErrorMode : public ErrorModeParser<ErrorMode>
{
public:
    [[cookcc::lex (".")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    [[cookcc::rule (start, "'A' prog")]]
    [[cookcc::rule (start, "'B' twice")]]
    void start () {}

    // testReduceBeforeError: a list could go on with an error after the first stmt, the program not
    [[cookcc::rule (prog, "stmt")]]
    void prog () { add ("prog"); }

    [[cookcc::rule (stmt, "'x' ';'")]]
    void stmt () { add ("x"); }

    [[cookcc::rule (stmt, "'{' list '}'")]]
    void block () { add ("block"); }

    [[cookcc::rule (stmt, "error ';'")]]
    void stmtBad () { add ("bad"); }

    [[cookcc::rule (list, "stmt")]]
    [[cookcc::rule (list, "list stmt")]]
    void list () {}

    // testReduceBeforeErrorEnds: the parser still sees that it is at the same token again. What
    // matters is that it ends, so the errors are not printed.
    [[cookcc::rule (twice, "'b' item 'b' error")]]
    [[cookcc::rule (twice, "item item")]]
    [[cookcc::rule (twice, "item")]]
    [[cookcc::rule (twice, "item 'b'")]]
    void twice () {}

    [[cookcc::rule (item, "'c' 'a' twice twice")]]
    [[cookcc::rule (item, "error")]]
    void item () {}

    bool yyParseError (int token)
    {
        if (token == 1)
        {
            add ("error of the error token");
        }
        else if (!m_quiet)
        {
            add (std::string ("error ") + (token == 0 ? '$' : static_cast<char> (token)));
        }
        if (++m_errors > 20)
        {
            throw std::runtime_error ("the parser repeats the same steps");
        }
        return false;
    }

    static int testMain (int, char**)
    {
        for (const char* input :
             {"Ax;", "Ax;;", "A{x;}};", "A{x;;}", "A{;;}", "Ax;}", "A{;};", "Bdd"})
        {
            ErrorMode parser;
            parser.m_quiet = input[0] == 'B';
            parser.yySetInput (std::string_view (input));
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

    bool m_quiet = false;
    int m_errors = 0;
};
