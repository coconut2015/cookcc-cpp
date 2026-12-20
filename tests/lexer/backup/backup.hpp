// Matches that have to go back, from one character up to many, and rules that share a function but
// have different tokens.

#include "../driver_input.hpp"
#include "backup_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = BackupLexer, output = "backup_lexer.hpp")]]
Backup : public BackupLexer<Backup>
{
public:
    enum class [[cookcc::tokens]]
    Token { A, ABCD, REPEAT, NUMBER, QUOTED, SPACE };

    // each "a" is tried as "abcd" first
    [[cookcc::lex ("a", token = A)]]
    [[cookcc::lex ("abcd", token = ABCD)]]
    [[cookcc::lex ("xy(zxy)*", token = REPEAT)]]
    [[cookcc::lex (R"([0-9]+([.][0-9]+)?)", token = NUMBER)]]
    [[cookcc::lex (R"([\x22][^\x22]*[\x22])", token = QUOTED)]]
    void show () { std::cout << "<" << yyText () << ">"; }

    // the same token for both
    [[cookcc::lex (R"([ \t]+)", token = SPACE)]]
    [[cookcc::lex (R"(\n)", token = SPACE)]]
    void space () {}

    // two rules that do not return a token
    [[cookcc::lex ("[bcd.]")]]
    [[cookcc::lex (R"([\x22xyz])")]]
    void other () { std::cout << "(" << yyText () << ")"; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void end () {}

#define GRAMMAR_HAS_MAIN
    static int testMain (int argc, char** argv)
    {
        DriverInput input (argc, argv);
        Backup lexer;
        input.setUp (lexer);
        while (int token = lexer.yyLex ())
        {
            std::cout << " " << token - yyTokenValue (Token::A) << " " << lexer.yyLength () << "\n";
        }
        return 0;
    }
};
