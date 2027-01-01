// Patterns that end with a backslash, or with one and spaces: in the comments of the generated code,
// it must not continue the comment on the next line. Not from CookCC: backslash.output was checked
// by hand.

#include "backslash_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = BackslashLexer, output = "backslash_lexer.hpp")]]
Backslash : public BackslashLexer<Backslash>
{
public:
    [[cookcc::lex (R"(\\)")]]
    void one () { std::cout << "backslash\n"; }

    [[cookcc::lex (R"(a\ )")]]
    void space () { std::cout << "a and a space\n"; }

    [[cookcc::lex (R"(b\  )")]]
    void spaces () { std::cout << "b and two spaces\n"; }

    [[cookcc::lex (R"(.|\n)")]]
    void other () { std::cout << "other\n"; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
