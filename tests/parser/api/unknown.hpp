// A character that no rule of the grammar uses, such as '@', still reaches the parser as a token
// of its own. The parser reports it and, as for a token number that is not in the grammar, cannot
// recover with the error token: the parse ends, and "3;" is not read. Not from CookCC:
// unknown.output was checked by hand.

#include "unknown_parser.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = UnknownParser, output = "unknown_parser.hpp", start = program)]]
Unknown : public UnknownParser<Unknown>
{
public:
    enum class [[cookcc::tokens]]
    Token { NUMBER };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    int number () { return std::stoi (std::string (yyText ())); }

    [[cookcc::lex ("[ \n]+")]]
    void space () {}

    [[cookcc::lex (".")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "")]]
    [[cookcc::rule (program, "program error ';'")]]
    void nothing () {}

    // std::endl, so that the number comes before the messages on stderr
    [[cookcc::rule (program, "program NUMBER ';'", args = 2)]]
    void print (int n) { std::cout << n << std::endl; }
};
