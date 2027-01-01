// What nocase and characters mean with the option utf8, and what they do not match. Each pattern
// starts with its own digit, so that one pattern cannot hide that another one matches too much.

#include "utf8case_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = Utf8CaseLexer, output = "utf8case_lexer.hpp", utf8 = true)]]
Utf8Case : public Utf8CaseLexer<Utf8Case>
{
public:
    [[cookcc::lex (R"(1\u00df)", nocase = true)]]
    void sharpS () { print ("sharp s"); }

    [[cookcc::lex ("2ss", nocase = true)]]
    void doubleS () { print ("double s"); }

    [[cookcc::lex (R"(3\ufb01)", nocase = true)]]
    void ligature () { print ("ligature"); }

    [[cookcc::lex (R"(4\u03c3)", nocase = true)]]
    void sigma () { print ("sigma"); }

    [[cookcc::lex ("5i", nocase = true)]]
    void letterI () { print ("i"); }

    [[cookcc::lex (R"(6stra(\u00df|ss)e)", nocase = true)]]
    void street () { print ("street"); }

    [[cookcc::lex (R"(7\u00e9)")]]
    void accent () { print ("accent"); }

    [[cookcc::lex ("8.")]]
    void anyone () { print ("any"); }

    [[cookcc::lex ("9[[:alpha:]]")]]
    void alpha () { print ("alpha"); }

    [[cookcc::lex ("0[[:alpha:]]", nocase = true)]]
    void alphaNoCase () { print ("alpha nocase"); }

    // XML, which CookCC reads, cannot have these two as they are
    [[cookcc::lex ("&[\ufffe\uffff]")]]
    void last () { print ("last"); }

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
        std::cout << what << " " << yyLength () << " [" << yyText () << "]\n";
    }
};
