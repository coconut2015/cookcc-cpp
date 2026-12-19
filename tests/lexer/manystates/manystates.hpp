// Keywords whose DFA has more than 255 states. A state of the full table is the offset of its row of
// 258 entries, so that the offsets pass 65535 and the table needs std::uint32_t.

#include "manystates_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = ManyStatesLexer, output = "manystates_lexer.hpp")]]
    ManyStates : public ManyStatesLexer<ManyStates>
{
public:
    [[cookcc::lex ("hydrogen")]]
    [[cookcc::lex ("helium")]]
    [[cookcc::lex ("lithium")]]
    [[cookcc::lex ("beryllium")]]
    [[cookcc::lex ("nitrogen")]]
    [[cookcc::lex ("phosphorus")]]
    [[cookcc::lex ("potassium")]]
    [[cookcc::lex ("manganese")]]
    [[cookcc::lex ("molybdenum")]]
    [[cookcc::lex ("praseodymium")]]
    void element () { print ("element"); }

    [[cookcc::lex ("amsterdam")]]
    [[cookcc::lex ("bucharest")]]
    [[cookcc::lex ("copenhagen")]]
    [[cookcc::lex ("johannesburg")]]
    [[cookcc::lex ("kathmandu")]]
    [[cookcc::lex ("ljubljana")]]
    [[cookcc::lex ("montevideo")]]
    [[cookcc::lex ("reykjavik")]]
    [[cookcc::lex ("ulaanbaatar")]]
    [[cookcc::lex ("washington")]]
    void capital () { print ("capital"); }

    [[cookcc::lex ("alligator")]]
    [[cookcc::lex ("butterfly")]]
    [[cookcc::lex ("chimpanzee")]]
    [[cookcc::lex ("dragonfly")]]
    [[cookcc::lex ("grasshopper")]]
    [[cookcc::lex ("hippopotamus")]]
    [[cookcc::lex ("kookaburra")]]
    [[cookcc::lex ("orangutan")]]
    [[cookcc::lex ("rhinoceros")]]
    [[cookcc::lex ("woodpecker")]]
    [[cookcc::lex ("yellowhammer")]]
    void animal () { print ("animal"); }

    [[cookcc::lex ("[a-z]+")]]
    void word () { print ("word"); }

    [[cookcc::lex ("[0-9]+")]]
    void integer () { print ("integer"); }

    // "12." and "12.e" go back to the integer
    [[cookcc::lex (R"([0-9]+"."[0-9]+)")]]
    void decimal () { print ("decimal"); }

    [[cookcc::lex (R"([ \n]+)")]]
    void space () {}

    [[cookcc::lex (".")]]
    void other () { print ("other"); }

    [[cookcc::lex ("<<EOF>>")]]
    int end () { return 0; }

private:
    void print (const char* kind) { std::cout << kind << " " << yyText () << "\n"; }
};
