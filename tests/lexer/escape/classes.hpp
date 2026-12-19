// CookCC tests/java/lexer/escape/classes.xcc: the class escapes \s, \d and \w. The rules that start
// with '$', '#' and '@' are not from CookCC.

#include "classes_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = ClassesLexer, output = "classes_lexer.hpp")]]
    Classes : public ClassesLexer<Classes>
{
public:
    // \s is any white space, not only the space
    [[cookcc::lex (R"(\s+)")]]
    void space () { std::cout << "space: " << yyText ().length () << "\n"; }

    [[cookcc::lex ("\\d+")]]
    void digits () { std::cout << "digits: " << yyText () << "\n"; }

    [[cookcc::lex (R"([\w-]+)")]]
    void word () { std::cout << "word: " << yyText () << "\n"; }

    [[cookcc::lex (R"("<"[^\s>]*">")")]]
    void tag () { std::cout << "tag: " << yyText () << "\n"; }

    [[cookcc::lex (R"("$"\w+)")]]
    void name () { std::cout << "name: " << yyText () << "\n"; }

    [[cookcc::lex (R"("#"[\s\d]+)")]]
    void numbers () { std::cout << "numbers: " << yyText () << "\n"; }

    // a negated class matches a new line too
    [[cookcc::lex ("\"@\"[[:^alnum:]]+")]]
    void rest () { std::cout << "rest: " << yyText ().length () << "\n"; }

    // a digit or white space never gets here
    [[cookcc::lex (R"(\D)")]]
    void other () { std::cout << "other: " << yyText () << "\n"; }

    [[cookcc::lex ("<<EOF>>")]]
    int end () { return 0; }
};
