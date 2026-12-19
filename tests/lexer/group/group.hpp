// CookCC tests/java/lexer/group/group.xcc: named groups, yyText ("name").

#include "group_lexer.hpp"

#include <iostream>
#include <stdexcept>

class [[cookcc::option (base = GroupLexer, output = "group_lexer.hpp",
                        lexer_table = "compressed")]] Group
    : public GroupLexer<Group>
{
public:
    [[cookcc::shortcut (ws, "[ \t]")]]
    [[cookcc::lex (R"(include" \""(?<file>[^"\n]+)\")")]]
    void include () { std::cout << "include [" << yyText ("file") << "]\n"; }

    [[cookcc::lex (R"(\\x(?<hex>[0-9a-fA-F]{1,2}))")]]
    void hex () { std::cout << "hex [" << yyText ("hex") << "]\n"; }

    [[cookcc::lex (R"("$"(?<name>[a-z]+))")]]
    [[cookcc::lex (R"p("${"(?<name>[a-z]+)"}")p")]]
    void variable () { std::cout << "variable [" << yyText ("name") << "]\n"; }

    [[cookcc::lex (R"(^(?<label>[a-z]+)/":")")]]
    void label () { std::cout << "label [" << yyText ("label") << "]\n"; }

    [[cookcc::lex (R"p("("(?<all>(?<sign>[+\-])[0-9]*)")")p")]]
    void number () { std::cout << "number [" << yyText ("all") << "] [" << yyText ("sign") << "]\n"; }

    [[cookcc::lex ("(?<key>[a-z]+){ws}*={ws}*(?<value>[0-9]+)")]]
    void set () { std::cout << "set [" << yyText ("key") << "] [" << yyText ("value") << "]\n"; }

    [[cookcc::lex (R"({ws}+|:|\n)")]]
    void ignore () {}

    [[cookcc::lex ("[a-z]+")]]
    void word ()
    {
        try
        {
            yyText ("name");
        }
        catch (const std::invalid_argument& ex)
        {
            std::cout << yyText () << ": " << ex.what () << "\n";
        }
    }

    [[cookcc::lex (R"("~"(?<last>[a-z]+)/<<EOF>>)")]]
    void last () { std::cout << "last [" << yyText ("last") << "] " << yyLength () << "\n"; }

    [[cookcc::lex (".")]]
    void other () { std::cout << "other [" << yyText () << "]\n"; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }
};
