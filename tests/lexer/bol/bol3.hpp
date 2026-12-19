// CookCC tests/java/lexer/bol/bol3.xcc: bol = true tracks the beginning of a line without ^.

#include "bol3_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = Bol3Lexer, output = "bol3_lexer.hpp",
                        bol = true)]] Bol3 : public Bol3Lexer<Bol3>
{
public:
    [[cookcc::lex ("abc")]]
    [[cookcc::lex (R"(.|\n)")]]
    void other () { std::cout << "*" << yyText () << " " << std::boolalpha << isBOL () << "*\n"; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
