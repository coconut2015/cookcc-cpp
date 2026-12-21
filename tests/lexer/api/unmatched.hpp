// Without a pattern for a character, CookCC's default rule copies it to the output, as flex's does.
// Not from CookCC: unmatched.output was checked by hand.

#include "unmatched_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = UnmatchedLexer, output = "unmatched_lexer.hpp")]]
Unmatched : public UnmatchedLexer<Unmatched>
{
public:
    [[cookcc::lex ("[a-z]+")]]
    void word () { std::cout << "<" << yyText () << ">"; }
};
