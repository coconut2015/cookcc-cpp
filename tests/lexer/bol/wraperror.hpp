// CookCC's LexerReadErrorTest: yyWrap () throws an exception once, and yyLex () is called again. A
// yySetBOL () call before the exception is for the first token after the switch, and not for the
// token being matched.

#include "run_error.hpp"
#include "wraperror_lexer.hpp"

#include <stdexcept>
#include <string>
#include <string_view>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = WrapErrorLexer, output = "wraperror_lexer.hpp", line_mode = true, yywrap = true)]]
WrapError : public WrapErrorLexer<WrapError>
{
public:
    [[cookcc::lex ("^!")]]
    void markAtBOL () { add ("BOL:"); }

    [[cookcc::lex ("!")]]
    void mark () { add ("MID:"); }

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

    bool yyWrap ()
    {
        if (m_wrapped)
        {
            return true;
        }
        m_wrapped = true;
        if (m_mode != ' ')
        {
            yySetInput (std::string_view ("!cd"));
            yySetBOL (m_mode == 'b');
        }
        throw std::runtime_error ("wrap");
    }

    static int testMain (int, char**)
    {
        // testWrapError: no other input; the first number is where reading fails as well
        run ("ab\n", -1, ' ');
        run ("ab", 1, ' ');
        run (std::string ("\nab\0", 4), 1, ' ');
        // testSetBOLBeforeWrapError: b is yySetBOL (true), m is yySetBOL (false)
        for (char mode : {'b', 'm'})
        {
            run (std::string ("\0ab", 3), -1, mode);
            run ("ab", -1, mode);
            run ("ab\n", -1, mode);
        }
        return 0;
    }

    std::string out;

private:
    static void run (const std::string& text, int failAt, char mode)
    {
        WrapError lexer;
        lexer.m_mode = mode;
        printText (text);
        std::cout << " " << failAt << " " << mode << " ->" << runError (lexer, text, failAt)
                  << "\n";
    }

    void add (const std::string& kind) { out += " " + kind + std::string (yyText ()); }

    char m_mode = ' ';
    bool m_wrapped = false;
};
