// CookCC tests/java/lexer/states/fileheader.xcc: prints the comment at the top of a file, with
// a lexer state for the block comment.

#include "fileheader_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = FileHeaderLexer, output = "fileheader_lexer.hpp")]]
FileHeader : public FileHeaderLexer<FileHeader>
{
public:
    [[cookcc::shortcut (ws, "[ \t]")]]
    [[cookcc::lex ("{ws}+")]]
    void ignore () {}

    [[cookcc::lex (R"("//".*\n)")]]
    void lineComment () { std::cout << yyText ().substr (2) << "\n"; }

    [[cookcc::lex (R"("/"[*]+)")]]
    void startComment () { yyBegin (BLOCKCOMMENT); }

    [[cookcc::lex (R"({ws}*[^ \t\r])")]]
    [[cookcc::lex ("<<EOF>>")]]
    int end () { return 0; }

    [[cookcc::lex (R"(^{ws}*[*])", state = "BLOCKCOMMENT")]]
    void star () {}

    [[cookcc::lex (R"({ws}*[*]+[/])", state = "BLOCKCOMMENT")]]
    void endComment () { yyBegin (INITIAL); }

    [[cookcc::lex ("{ws}+", state = "BLOCKCOMMENT")]]
    [[cookcc::lex (R"([^ \t*/]+)", state = "BLOCKCOMMENT")]]
    [[cookcc::lex (".", state = "BLOCKCOMMENT")]]
    void text () { yyEcho (); }

    [[cookcc::lex ("<<EOF>>", state = "BLOCKCOMMENT")]]
    int endInComment () { return 0; }
};
