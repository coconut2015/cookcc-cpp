// Values that can be moved but not assigned, through an optional symbol and the error recovery. Not
// from CookCC: constmember.output was checked by hand.

#include "constmember_parser.hpp"

#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

struct Name
{
    const std::string text;
};

class
[[cookcc::option (base = ConstMemberParser, output = "constmember_parser.hpp", start = all)]]
ConstMember : public ConstMemberParser<ConstMember>
{
public:
    enum class [[cookcc::tokens]]
    Token { WORD };

    [[cookcc::lex ("[a-z]+", token = WORD)]]
    Name word () { return Name{std::string (yyText ())}; }

    [[cookcc::lex (";")]]
    int semicolon () { return ';'; }

    [[cookcc::lex (R"(.|\n)")]]
    void skip () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (all, "line*")]]
    void all () {}

    [[cookcc::rule (line, "WORD? ';'", args = 1)]]
    void line (const YYValue& value)
    {
        const Name* name = std::get_if<Name> (&value);
        std::cout << (name ? name->text : "none") << "\n";
    }

    [[cookcc::rule (line, "error ';'")]]
    void bad () { std::cout << "error\n"; }

    bool yyParseError (int) { return false; }

    static int testMain (int, char**)
    {
        ConstMember parser;
        parser.yySetInput (std::string_view ("a; ; b b; a long name; c;"));
        return parser.yyParse ();
    }
};
