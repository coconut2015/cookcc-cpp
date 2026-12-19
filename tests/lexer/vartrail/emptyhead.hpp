// CookCC tests/java/lexer/vartrail/emptyhead.xcc: trailing context whose head can be empty.

#include "emptyhead_lexer.hpp"

#include <iostream>
#include <string_view>

class [[cookcc::option (base = EmptyHeadLexer, output = "emptyhead_lexer.hpp")]]
    EmptyHead : public EmptyHeadLexer<EmptyHead>
{
public:
    // comes first, so that it wins on a "b" that has no "a" before it
    [[cookcc::lex ("b+")]]
    void b () { std::cout << "b: " << yyText () << "\n"; }

    // a* can be empty: CookCC warns, since without the rule above the lexer would match no text
    // on a "b" again and again
    [[cookcc::lex ("a*/b+")]]
    void a () { std::cout << "a: " << yyText () << "\n"; }

    [[cookcc::lex (R"(.|\n)")]]
    void other ()
    {
        // Java's String.trim ()
        std::string_view text = yyText ();
        while (!text.empty () && static_cast<unsigned char> (text.front ()) <= ' ')
        {
            text.remove_prefix (1);
        }
        while (!text.empty () && static_cast<unsigned char> (text.back ()) <= ' ')
        {
            text.remove_suffix (1);
        }
        std::cout << "char: " << text << "\n";
    }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
