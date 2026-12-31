// UTF-8 text in the user guide (docs_src/guide/lexer.rst).
#include "utf8names_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = Utf8NamesLexer, output = "utf8names_lexer.hpp",
                        utf8 = true, position = true)]]
Utf8Names : public Utf8NamesLexer<Utf8Names>
{
public:
    // ASCII letters, and everything outside ASCII
    [[cookcc::lex (R"([a-zA-Z\x80-\u{10ffff}]+)")]]
    void name ()
    {
        std::cout << yyText () << ": column " << yyColumn () << ", length " << yyLength () << "\n";
    }

    [[cookcc::lex (R"(.|\n)")]]
    void other () {}

    [[cookcc::lex ("<<EOF>>")]]
    int end () { return 0; }
};
