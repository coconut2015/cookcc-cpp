// A character literal above 127 as a token has the number that CookCC gives it, also where char is
// signed. Not from CookCC: highchar.output was checked by hand.

#include "highchar_parser.hpp"

#include <iostream>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = HighCharParser, output = "highchar_parser.hpp", start = all)]]
HighChar : public HighCharParser<HighChar>
{
public:
    [[cookcc::lex (R"(\xe9)", token = '\xe9')]]
    [[cookcc::lex (R"(\xff)", token = '\377')]]
    [[cookcc::lex ("A", token = '\x41')]]
    [[cookcc::lex (R"(\')", token = '\'')]]
    [[cookcc::lex (R"(\n)", token = '\n')]]
    [[cookcc::lex ("[+]", token = '+')]]
    void single () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (all, R"('\xe9' '\xff' 'A' '\'' '\n' '+')")]]
    void all () { std::cout << "all\n"; }

    static int testMain (int, char**)
    {
        const std::string text = "\xe9\xff" "A'\n+";
        HighChar tokens;
        tokens.yySetInput (std::string_view (text));
        for (int i = 0; i < 7; ++i)
        {
            std::cout << tokens.yyLex () << "\n";
        }
        HighChar parser;
        parser.yySetInput (std::string_view (text));
        return parser.yyParse ();
    }
};
