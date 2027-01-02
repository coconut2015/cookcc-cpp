// Captured tokens stay when an action throws and yyParse () is called again, and yyReset () drops
// them.
// Not from CookCC: capturethrow.output was checked by hand.

#include "capturethrow_parser.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

#define GRAMMAR_HAS_MAIN

class
[[cookcc::option (base = CaptureThrowParser, output = "capturethrow_parser.hpp", start = all)]]
CaptureThrow : public CaptureThrowParser<CaptureThrow>
{
public:
    enum class [[cookcc::tokens]]
    Token { COMMENT, WORD };

    [[cookcc::ignore (list = "COMMENT", capture = "COMMENT")]]
    [[cookcc::lex ("#[a-z]", token = COMMENT)]]
    [[cookcc::lex ("[a-z]", token = WORD)]]
    std::string text () { return std::string (yyText ()); }

    [[cookcc::lex ("!")]]
    void fail () { throw std::runtime_error ("fail"); }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (all, "WORD")]]
    void all (const std::string& word)
    {
        std::cout << word << ":";
        for (const YYCaptured& captured : yyGetCapturedTerminals (1))
        {
            std::cout << " " << std::get<std::string> (captured.value);
        }
        std::cout << "\n";
    }

    void parse ()
    {
        try
        {
            int result = yyParse ();
            std::cout << "result " << result << "\n";
        }
        catch (const std::runtime_error&)
        {
            std::cout << "caught\n";
        }
    }

    static int testMain (int, char**)
    {
        CaptureThrow parser;
        parser.yySetInput (std::string_view ("#a#b!#cx"));
        parser.parse ();
        parser.parse ();

        parser.yyReset ();
        parser.yySetInput (std::string_view ("#d!"));
        parser.parse ();
        parser.yyReset ();
        parser.yySetInput (std::string_view ("#ey"));
        parser.parse ();
        return 0;
    }
};
