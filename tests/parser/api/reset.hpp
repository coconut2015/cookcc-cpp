// CookCC's tests/java/parser/api/reset: parses twice with the same parser, with reset () in between.

#include "reset_parser.hpp"

#include <fstream>
#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = ResetParser, output = "reset_parser.hpp",
                        start = program)]] Reset : public ResetParser<Reset>
{
public:
    enum class [[cookcc::tokens]] Token { NUMBER };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number () { return std::stol (std::string (yyText ())); }

    [[cookcc::lex ("[+;]")]]
    int punctuation () { return yyText ()[0]; }

    [[cookcc::lex (R"(.|\n)")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "")]]
    void program () {}

    [[cookcc::rule (program, "program stmt")]]
    void count () { ++m_count; }

    [[cookcc::rule (stmt, "sum ';'", args = 1)]]
    void print (long sum)
    {
        // Java gives null when the grammar captures nothing
        std::cout << m_count << ": " << sum << ", captured "
                  << (getCapturedTerminals (1).empty () ? "null" : "something") << "\n";
    }

    [[cookcc::rule (stmt, "error ';'")]]
    void error () { std::cout << m_count << ": error\n"; }

    [[cookcc::rule (sum, "NUMBER")]]
    long sum (long a) { return a; }

    [[cookcc::rule (sum, "sum '+' NUMBER", args = (1, 3))]]
    long sum (long a, long b) { return a + b; }

    static int testMain (int, char** argv)
    {
        Reset parser;
        for (int i = 0; i < 2; ++i)
        {
            std::ifstream in (argv[1], std::ios::binary);
            parser.reset ();
            parser.setInput (in);
            parser.m_count = 1;
            int result = parser.yyParse ();
            std::cout << "returned " << result << "\n";
        }
        return 0;
    }

private:
    int m_count = 1;
};
