// Long tokens in line mode, with the option for them: a '\n' ends a token, also one whose pattern goes
// on after it.

#include "longlines_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = LongLinesLexer, output = "longlines_lexer.hpp", line_mode = true,
                        long_tokens = true)]]
LongLines : public LongLinesLexer<LongLines>
{
public:
    [[cookcc::lex ("[#][^!]*")]]
    void text () { show ("text"); }

    [[cookcc::lex ("[a-z]+")]]
    void name () { show ("name"); }

    [[cookcc::lex (R"([ \n]+)")]]
    void space () { show ("space"); }

    [[cookcc::lex ("!")]]
    void end () { show ("end"); }

private:
    void show (const char* kind)
    {
        std::cout << yyGetLineNumber () << ": " << kind << " " << yyLength () << "\n";
    }
};
