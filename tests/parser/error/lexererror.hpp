// CookCC's ErrorRecoveryTest.testErrorTokenFromLexer and testReservedValuesMessage: a lexer can
// return 1, the error token, to start the error recovery, also when yyParseError () ends the parse
// for a token that no rule uses, as the default one does. In the message, it is a char.

#include "lexererror_parser.hpp"

#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = LexerErrorParser, output = "lexererror_parser.hpp", start = list)]]
LexerError : public LexerErrorParser<LexerError>
{
public:
    [[cookcc::lex ("#")]]
    int bad () { return 1; }

    [[cookcc::lex ("[2-4]")]]
    int digit () { return yyText ()[0] - '0'; }

    [[cookcc::lex (".")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    [[cookcc::rule (list, "stmt")]]
    [[cookcc::rule (list, "list stmt")]]
    void list () {}

    [[cookcc::rule (stmt, "'a' ';'")]]
    void stmt () { std::cout << "  good\n"; }

    [[cookcc::rule (stmt, "error ';'")]]
    void stmtBad () { std::cout << "  bad\n"; }

    // what the default one does, on the standard output
    bool yyParseError (int token)
    {
        std::cout << "  " << yyGetErrorMessage (token) << "\n";
        return yyIsUnhandledTerminal (token);
    }

    static int testMain (int, char**)
    {
        for (const char* input :
             {"a;#;a;", "#;", "a#;a;", "a###;a;", "a;#", "x;a;", "2;a;", "3;a;", "4;a;"})
        {
            LexerError parser;
            parser.yySetInput (std::string_view (input));
            std::cout << input << "\n";
            int result = parser.yyParse ();
            std::cout << "  -> " << result << "\n";
        }
        return 0;
    }
};
