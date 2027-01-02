// CookCC's ErrorRecoveryTest.testReservedValues and testReservedValueInRecovery: the parser uses
// the token values 1 to 4 itself, for the error token, for unknown tokens and for the tokens of the
// ignore and capture lists. From the lexer, they are tokens that no rule uses. An action returns a
// char of the input as the token, except for a digit, which is the value itself.

#include "reserved_parser.hpp"

#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = ReservedParser, output = "reserved_parser.hpp", start = start)]]
Reserved : public ReservedParser<Reserved>
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        SPACE, COMMENT
    };

    [[cookcc::lex (" ", token = SPACE)]]
    void space () {}

    [[cookcc::lex ("#", token = COMMENT)]]
    void comment () {}

    [[cookcc::lex ("[0-9]")]]
    int digit () { return yyText ()[0] - '0'; }

    [[cookcc::lex (".")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (start, "'A' stmt")]]
    [[cookcc::rule (start, "'B' prog")]]
    [[cookcc::ignore (list = "SPACE COMMENT", capture = "COMMENT")]]
    void start () {}

    // testReservedValues
    [[cookcc::rule (stmt, "'a' tail ';'")]]
    void stmt () { add ("ok"); }

    [[cookcc::rule (stmt, "error ';'")]]
    void stmtBad () { add ("bad"); }

    [[cookcc::rule (tail, "")]]
    [[cookcc::rule (tail, "'b'")]]
    void tail () {}

    // testReservedValueInRecovery
    [[cookcc::rule (prog, "first 'c'")]]
    void prog () { add ("prog"); }

    [[cookcc::rule (prog, "'d' first error")]]
    void progBad () { add ("d"); }

    [[cookcc::rule (first, "'y' ';'")]]
    void first () { add ("first"); }

    [[cookcc::rule (first, "error ';'")]]
    void firstBad () { add ("bad"); }

    bool yyParseError (int token)
    {
        add ("error " + (token < 32 ? std::to_string (token)
                                    : std::string (1, static_cast<char> (token))));
        return false;
    }

    static int testMain (int, char**)
    {
        run ("Aab;");
        run ("A a # b ;");
        // 5 is a char that the grammar does not use, and not one of the parser's values
        for (char c : {'1', '2', '3', '4', '5'})
        {
            const std::string s (1, c);
            for (const std::string& input :
                 {s + ";", s + s + ";", "ab" + s + ";", "a" + s + ";", "ab;" + s, s})
            {
                run ("A" + input);
            }
        }
        for (const char* input : {"By;c", "Bb;c", "Bb;1;c", "By;1;c", "Bb;x;c"})
        {
            run (input);
        }
        return 0;
    }

private:
    static void run (const std::string& input)
    {
        Reserved parser;
        parser.yySetInput (std::string_view (input));
        std::cout << input << ":";
        int result = parser.yyParse ();
        std::cout << " -> " << result << "\n";
    }

    void add (const std::string& text) { std::cout << " [" << text << "]"; }
};
