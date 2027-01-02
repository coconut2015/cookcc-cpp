// Values that can be copied, but whose move constructor is deleted. The action returns a const
// value, which is copied and not moved. Not from CookCC: copyonly.output was worked out by hand.

#include "copyonly_parser.hpp"

#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

struct CopyOnly
{
    explicit CopyOnly (int n) : number (n) {}
    CopyOnly (const CopyOnly&) = default;
    CopyOnly (CopyOnly&&) = delete;

    const int number;
};

class
[[cookcc::option (base = CopyOnlyParser, output = "copyonly_parser.hpp", start = all)]]
CopyOnlyValues : public CopyOnlyParser<CopyOnlyValues>
{
public:
    enum class [[cookcc::tokens]]
    Token { NUMBER };

    [[cookcc::lex ("[0-9]", token = NUMBER)]]
    const CopyOnly number () { return CopyOnly (yyText ()[0] - '0'); }

    [[cookcc::lex ("[+;]")]]
    int punctuation () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (all, "")]]
    void all () {}

    [[cookcc::rule (all, "all sum ';'", args = 2)]]
    void all (const CopyOnly& sum) { std::cout << sum.number << "\n"; }

    [[cookcc::rule (sum, "NUMBER")]]
    const CopyOnly sum (const CopyOnly& a) { return CopyOnly (a.number); }

    [[cookcc::rule (sum, "sum '+' NUMBER", args = (1, 3))]]
    const CopyOnly sum (const CopyOnly& a, const CopyOnly& b)
    {
        return CopyOnly (a.number + b.number);
    }

    static int testMain (int, char**)
    {
        CopyOnlyValues parser;
        parser.yySetInput (std::string_view ("1+2+4;5;"));
        return parser.yyParse ();
    }
};
