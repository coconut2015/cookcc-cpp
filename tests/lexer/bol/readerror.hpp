// CookCC's LexerReadErrorTest.testReadError: a lexer that goes on after an exception from its input
// finds the same tokens, wherever the input fails.

#include "readerror_lexer.hpp"
#include "run_error.hpp"

#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = ReadErrorLexer, output = "readerror_lexer.hpp", line_mode = true)]]
ReadError : public ReadErrorLexer<ReadError>
{
public:
    [[cookcc::lex ("^[a-z]+")]]
    void wordAtBOL () { add ("BOL:"); }

    [[cookcc::lex ("[a-z]+")]]
    void word () { add ("MID:"); }

    [[cookcc::lex (R"(\n)")]]
    void newLine () { out += " NL" + std::to_string (yyGetLineNumber ()); }

    [[cookcc::lex (R"(\0)")]]
    void nul () { out += " NUL"; }

    [[cookcc::lex ("^<<EOF>>")]]
    int eofAtBOL ()
    {
        out += " BOLEOF";
        return 0;
    }

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        out += " EOF";
        return 0;
    }

    static int testMain (int, char**)
    {
        for (const std::string& text : {std::string ("ab\nab\0ab\n\nab", 12), std::string ()})
        {
            printText (text);
            std::cout << " ->\n";
            for (int failAt = -1; failAt <= static_cast<int> (text.size ()); ++failAt)
            {
                ReadError lexer;
                std::cout << "  " << failAt << ":" << runError (lexer, text, failAt) << "\n";
            }
        }
        return 0;
    }

    std::string out;

private:
    void add (const std::string& kind) { out += " " + kind + std::string (yyText ()); }
};
