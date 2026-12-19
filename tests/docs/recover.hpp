// Error recovery (docs_src/guide/error-recovery.rst): skips the rest of a bad line.
#include "recover_parser.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = RecoverParser, output = "recover_parser.hpp",
                        start = program)]] Recover
    : public RecoverParser<Recover>
{
public:
    enum class [[cookcc::tokens]] Token
    {
        NUMBER [[cookcc::token_name ("a number")]],
        ADD [[cookcc::left]]
    };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number () { return std::stol (std::string (yyText ())); }

    [[cookcc::lex ("'+'", token = ADD)]]
    [[cookcc::lex ("[ \t\r]+")]]
    void skip () {}

    [[cookcc::lex (R"(\n)")]]
    int newLine ()
    {
        ++m_line;
        return '\n';
    }

    [[cookcc::lex (".")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void end () {}

    // [rules]
    [[cookcc::rule (program, "line*")]]
    void program () { std::cout << m_errors << " errors\n"; }

    [[cookcc::rule (line, "expr '\\n'", args = 1)]]
    void print (long value) { std::cout << value << "\n"; }

    // the parser drops the tokens up to the end of the line
    [[cookcc::rule (line, "error '\\n'")]]
    void badLine () {}

    [[cookcc::rule (expr, "NUMBER")]]
    long same (long value) { return value; }

    [[cookcc::rule (expr, "expr ADD expr", args = (1, 3))]]
    long add (long a, long b) { return a + b; }

    bool yyParseError (int token)
    {
        ++m_errors;
        std::cout << "line " << m_line << ": " << yyGetErrorMessage (token) << "\n";
        return false;
    }
    // [rules end]

private:
    int m_line = 1;
    int m_errors = 0;
};
