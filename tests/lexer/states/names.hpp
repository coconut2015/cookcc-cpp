// Lexer states with names that the generated code could use for its own variables. Compilers warn
// about a variable that hides a state (-Wshadow, and C4458 of MSVC), which fails the test.

#include "names_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = NamesLexer, output = "names_lexer.hpp")]]
Names : public NamesLexer<Names>
{
public:
    [[cookcc::lex ("<")]]
    void toStart () { yyBegin (start); }

    [[cookcc::lex ("[0-9]+", state = "start")]]
    void number () { std::cout << "[start " << yyText () << "]"; }

    [[cookcc::lex (">", state = "start")]]
    void toState () { yyBegin (state); }

    [[cookcc::lex ("[a-z]+", state = "state")]]
    void word () { std::cout << "[state " << yyText () << "]"; }

    [[cookcc::lex ("[{]", state = "state")]]
    void toEnd () { yyBegin (end); }

    [[cookcc::lex ("[a-z]+", state = "end")]]
    void last () { std::cout << "[end " << yyText () << "]"; }

    [[cookcc::lex ("[}]", state = "end")]]
    void toInitial () { yyBegin (INITIAL); }

    // a named group and variable trailing context have code of their own
    [[cookcc::lex ("(?<key>[a-z]+)=")]]
    void key () { std::cout << "[key " << yyText ("key") << "]"; }

    [[cookcc::lex ("[0-9]+/[0-9a-f]+h")]]
    void trail () { std::cout << "[trail " << yyText () << "]"; }
};
