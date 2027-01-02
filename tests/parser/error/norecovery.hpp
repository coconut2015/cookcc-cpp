// CookCC's ErrorRecoveryTest.testReservedValuesMessage: without recovery, the token values that the
// parser uses itself are syntax errors as well. 3 is the one of the ignore list.

#include "norecovery_parser.hpp"

#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = NoRecoveryParser, output = "norecovery_parser.hpp", recovery = false)]]
NoRecovery : public NoRecoveryParser<NoRecovery>
{
public:
    enum class [[cookcc::tokens]]
    Token
    {
        SPACE
    };

    [[cookcc::lex (" ", token = SPACE)]]
    void space () {}

    [[cookcc::lex ("[1-4]")]]
    int digit () { return yyText ()[0] - '0'; }

    [[cookcc::lex (".")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (prog, "'a'")]]
    [[cookcc::ignore (list = "SPACE")]]
    void prog () {}

    static int testMain (int, char**)
    {
        for (const char* input : {"a", " a ", "1", "1a", "a1", "2", "2a", "a2", "3", "3a", "a3",
                                  "4", "4a", "a4"})
        {
            NoRecovery parser;
            parser.yySetInput (std::string_view (input));
            std::cout << input << ":" << parser.yyParse () << "\n";
        }
        return 0;
    }
};
