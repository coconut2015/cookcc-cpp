// CookCC tests/java/lexer/vartrail/vartrail.xcc: trailing context where neither part has a fixed
// length.

#include "vartrail_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = VarTrailLexer, output = "vartrail_lexer.hpp")]]
    VarTrail : public VarTrailLexer<VarTrail>
{
public:
    // the end of r can also be the start of s
    [[cookcc::lex ("zx*/xy*")]]
    void head () { std::cout << "head: " << yyText () << "\n"; }

    [[cookcc::lex ("xy*")]]
    void tail () { std::cout << "tail: " << yyText () << "\n"; }

    // the longest r whose rest matches s
    [[cookcc::lex (R"([a-z]+/[a-z0-9]*":")")]]
    void name () { std::cout << "name: " << yyText () << "\n"; }

    // with $ at the end
    [[cookcc::lex (R"(.+/"="[ ]*[0-9]+$)")]]
    void key () { std::cout << "key: " << yyText () << "\n"; }

    [[cookcc::lex ("(?i:q+)/Q*!")]]
    void nocase () { std::cout << "nocase: " << yyText () << "\n"; }

    // a named group in r
    [[cookcc::lex ("#(?<word>[a-z]+)[0-9]*/[0-9]*;")]]
    void group () { std::cout << "group: " << yyText () << " " << yyText ("word") << "\n"; }

    // the branches of | meet again, and [a-z] next to e
    [[cookcc::lex (R"((x|[a-z])+e/[a-z]*"!")")]]
    void e () { std::cout << "e: " << yyText () << "\n"; }

    [[cookcc::lex ("[ \t\n]+")]]
    void space () {}

    [[cookcc::lex (".")]]
    void other () { std::cout << "char: " << yyText () << "\n"; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
