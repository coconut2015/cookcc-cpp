// The only int is the value of the start symbol, and its action has a const overload without a tag.
// Not from CookCC: intstart.output was worked out by hand.

#include "intstart_parser.hpp"

#include <iostream>
#include <string_view>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = IntStartParser, output = "intstart_parser.hpp", start = start)]]
IntStart : public IntStartParser<IntStart>
{
public:
    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (start, "")]]
    int finish () { return 7; }

    int finish () const { return 8; }

    static int testMain (int, char**)
    {
        IntStart parser;
        parser.yySetInput (std::string_view (""));
        std::cout << parser.yyParse () << "\n";
        return 0;
    }
};
