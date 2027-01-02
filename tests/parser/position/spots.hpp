// Positions that CookCC's tests do not cover, or only in part: error tokens that cover nothing,
// that grow and whose token was dropped, the values 1 to 4 from the lexer, symbols that match
// nothing, symbols that a rule does not have, inputs in inputs, and yyReset (). The first char of
// each input picks the rule.
#include "spots_parser.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = SpotsParser, output = "spots_parser.hpp", start = start,
                        position = true, yywrap = true)]]
Spots : public SpotsParser<Spots>
{
public:
    enum class [[cookcc::tokens]]
    Token { WORD };

    [[cookcc::lex (R"([ \n]+)")]]
    void space () {}

    [[cookcc::lex ("[v-z]+", token = WORD)]]
    void word () {}

    // the rest of the input is not part of the token
    [[cookcc::lex ("[!]")]]
    int drop ()
    {
        yyResetBuffer ();
        return '!';
    }

    // a word starts in the input "inc", and can end in this one
    [[cookcc::lex ("[@]")]]
    void include () { yyPushInput (std::string_view ("\nw"), "inc"); }

    [[cookcc::lex ("[%]")]]
    int less ()
    {
        // an empty token, but still a token
        yyLess (0);
        yyBegin (REST);
        return '%';
    }

    [[cookcc::lex ("%", state = "REST")]]
    void rest () {}

    [[cookcc::lex (".", state = "INITIAL,REST")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>", state = "INITIAL,REST", token = $)]]
    void eof () {}

    [[cookcc::rule (start, "'A' only")]]
    [[cookcc::rule (start, "'B' item 'c'")]]
    [[cookcc::rule (start, "'E' none 'q'")]]
    [[cookcc::rule (start, "'I' WORD")]]
    [[cookcc::rule (start, "'I' WORD WORD")]]
    [[cookcc::rule (start, "'L' '%' none")]]
    [[cookcc::rule (start, "'S' stmt")]]
    [[cookcc::rule (start, "'T' late")]]
    [[cookcc::rule (start, "'Z' '!'")]]
    void start ()
    {
        print ("start", 0);
        print ("second", 2);
    }

    [[cookcc::rule (start, "'R' 'r'")]]
    void range ()
    {
        for (int symbol : {-1, 3})
        {
            try
            {
                yyGetEndColumn (symbol);
                std::cout << " no error";
            }
            catch (const std::out_of_range& ex)
            {
                std::cout << " [" << ex.what () << "]";
            }
        }
    }

    [[cookcc::rule (only, "'a' 'b'")]]
    void only () { print ("ab", 0); }

    [[cookcc::rule (only, "error")]]
    [[cookcc::rule (item, "error")]]
    void bad () { print ("bad", 1); }

    [[cookcc::rule (item, "'d'")]]
    void item () {}

    [[cookcc::rule (none, "")]]
    void none () { print ("none", 0); }

    [[cookcc::rule (stmt, "error ';'")]]
    void stmtBad () { print ("bad", 1); }

    // a token skipped after the 'n' is not part of the error token
    [[cookcc::rule (late, "error 'n' ';'")]]
    void lateBad () { print ("bad", 1); }

    [[cookcc::rule (stmt, "'n' 'm' ';'")]]
    void stmt () {}

    bool yyParseError (int)
    {
        std::string message = yyGetErrorMessage (0);
        std::cout << " {" << message.substr (0, message.find (": syntax")) << "}";
        if (m_drop)
        {
            yyPopLookahead ();
            // there is no lookahead now, so it is where the token was
            message = yyGetErrorMessage (0);
            std::cout << " {" << message.substr (0, message.find (": syntax")) << "}";
        }
        if (++m_errors > 20)
        {
            throw std::runtime_error ("the parser repeats the same steps");
        }
        return false;
    }

    bool yyWrap ()
    {
        if (yyInputStackSize () > 0)
        {
            yyPopInput ();
            return false;
        }
        return true;
    }

    static int testMain (int, char**)
    {
        Spots parser;
        for (const char* input :
             {"Aab", "Ab", "Aa", "A", "A  ", "Abb", "Bzc", "E  q", "E\n\nq", "R r", "S\x01;",
              "S\x01\x02;", "S n\n\x01 ;", "S n n ;", "T\x01n\x01;", "I@", "I@x", "I@ x", "L%",
              "Z!abc\nd"})
        {
            for (bool drop : {false, true})
            {
                if (drop && input[0] != 'B' && input != std::string ("Ab"))
                {
                    continue;
                }
                parser.yyReset ();
                parser.m_errors = 0;
                parser.m_drop = drop;
                parser.yySetInput (std::string_view (input), "in");
                for (const char* c = input; *c; ++c)
                {
                    if (*c == '\n')
                    {
                        std::cout << "\\n";
                    }
                    else if (*c < ' ')
                    {
                        std::cout << "\\" << static_cast<int> (*c);
                    }
                    else
                    {
                        std::cout << *c;
                    }
                }
                std::cout << (drop ? " (drop)" : "") << ":";
                int result = parser.yyParse ();
                std::cout << " -> " << result << "\n";
            }
        }
        return 0;
    }

private:
    void print (const char* what, int symbol)
    {
        std::cout << " [" << what << " " << yyGetInputName (symbol) << " " << yyGetLine (symbol)
                  << ":" << yyGetColumn (symbol) << "@" << yyGetOffset (symbol) << "-"
                  << yyGetEndLine (symbol) << ":" << yyGetEndColumn (symbol) << "@"
                  << yyGetEndOffset (symbol) << "]";
    }

    int m_errors = 0;
    bool m_drop = false;
};
