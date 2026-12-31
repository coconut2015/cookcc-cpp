// Characters outside ASCII with the option utf8: classes, nocase, trailing context of each kind,
// named groups, and a byte that is not part of a character.

#include "utf8_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = Utf8Lexer, output = "utf8_lexer.hpp", utf8 = true)]]
Utf8 : public Utf8Lexer<Utf8>
{
public:
    [[cookcc::lex ("[а-я]+")]]
    void cyrillic () { print ("cyrillic"); }

    // s and k also match U+017F and U+212A, which have 2 and 3 bytes
    [[cookcc::lex ("task/[a-z]+", nocase = true)]]
    void task () { print ("task"); }

    [[cookcc::lex ("x+/[é中]")]]
    void before () { print ("before"); }

    [[cookcc::lex ("[é中]+/[中😀]+x")]]
    void split () { print ("split"); }

    [[cookcc::lex (R"p("<"(?<name>.+)=(?<value>[^=>])">")p")]]
    void pair () { std::cout << "pair [" << yyText ("name") << "] [" << yyText ("value") << "]\n"; }

    [[cookcc::lex ("#(?<left>[a-z]+)[é中](?<right>.+);")]]
    void scan () { std::cout << "scan [" << yyText ("left") << "] [" << yyText ("right") << "]\n"; }

    [[cookcc::lex ("@[é中😀](?<number>[0-9]+)")]]
    void number () { std::cout << "number [" << yyText ("number") << "]\n"; }

    [[cookcc::lex ("→.*")]]
    void less ()
    {
        yyLess (3);
        print ("less");
    }

    // the same characters as escapes of C++ and of the pattern
    [[cookcc::lex ("na\u00efve")]]
    [[cookcc::lex (R"(\u65e5\u{672c})")]]
    void escapes () { print ("escapes"); }

    [[cookcc::lex (R"(\n)")]]
    void newLine () {}

    [[cookcc::lex (".")]]
    void other () { print ("other"); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

private:
    void
    print (const char* what)
    {
        std::cout << what << " " << yyLength () << " [" << yyText () << "]\n" << std::flush;
    }
};
