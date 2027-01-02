// Rules that share a function, with others of the same function in between that cannot share their
// code, and matches that have to go back at the beginning of a line, at the end of the input and from
// one input to the next. The input file is not used, only the buffer size.

#include "../driver_input.hpp"
#include "gaps_lexer.hpp"

#include <iostream>
#include <string>
#include <utility>

class [[cookcc::option (base = GapsLexer, output = "gaps_lexer.hpp", yywrap = true)]]
Gaps : public GapsLexer<Gaps>
{
public:
    enum class [[cookcc::tokens]]
    Token { DECIMAL, PERCENT, HEX, LETTER, START, WORD, LAST };

    // the one in the middle has trailing context
    [[cookcc::lex ("[0-9]+", token = DECIMAL)]]
    [[cookcc::lex ("[0-9]+/%", token = PERCENT)]]
    [[cookcc::lex ("0x[0-9a-f]+", token = HEX)]]
    std::string number () { return std::string (yyText ()); }

    // the second does not return a token
    [[cookcc::lex ("[a-z]", token = LETTER)]]
    [[cookcc::lex ("[ %]")]]
    [[cookcc::lex ("^abc", token = START)]]
    [[cookcc::lex ("uvwxyz", token = WORD)]]
    [[cookcc::lex ("uvw<<EOF>>", token = LAST)]]
    void text () {}

    [[cookcc::lex (R"(\n)")]]
    void newLine () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void end () {}

    bool yyWrap ()
    {
        if (m_more.empty ())
        {
            return true;
        }
        m_text = std::exchange (m_more, "");
        yySetInput (std::string_view (m_text));
        return false;
    }

#define GRAMMAR_HAS_MAIN
    static int testMain (int argc, char** argv)
    {
        // the second text is the input after the first one ends
        const std::pair<const char*, const char*> inputs[] = {
            {"12 34% 0x1f 0xg 0x", ""},
            {"abc\nabx abc\nab", ""},
            {"uvw uvwxyz uvwxy", ""},
            {"uvw", ""},
            {"uv", ""},
            {"uv", "w"},
            {"uv", "x"},
            {"uvwx", "yz"},
            {"0x", "ff 7"},
            {"0", "xyz"},
            {"a", "bc"},
            {"12", "%"}};
        for (const auto& [text, more] : inputs)
        {
            Gaps lexer;
            lexer.m_more = more;
            if (argc > 2 && std::atoi (argv[2]) > 0)
            {
                lexer.yySetBufferSize (static_cast<std::size_t> (std::atoi (argv[2])));
            }
            lexer.yySetInput (std::string_view (text));
            while (int token = lexer.yyLex ())
            {
                int number = token - yyTokenValue (Token::DECIMAL);
                std::cout << number << " <" << lexer.yyText () << ">";
                if (number < 3)
                {
                    std::cout << " " << std::get<std::string> (lexer.yyValue ());
                }
                std::cout << "\n";
            }
            std::cout << "--\n";
        }
        return 0;
    }

private:
    std::string m_text;
    std::string m_more;
};
