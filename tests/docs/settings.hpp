// Named groups (docs_src/guide/lexer.rst).
#include "settings_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = SettingsLexer, output = "settings_lexer.hpp")]]
    Settings : public SettingsLexer<Settings>
{
public:
    [[cookcc::lex ("(?<key>[a-z]+)=(?<value>[0-9]+)")]]
    void setting () { std::cout << yyText ("key") << " is " << yyText ("value") << "\n"; }

    [[cookcc::lex (R"(.|\n)")]]
    void other () {}

    [[cookcc::lex ("<<EOF>>")]]
    int end () { return 0; }
};
