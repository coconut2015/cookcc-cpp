// A grammar with only rules: the class has its own yyLex (). Also runs a second input after a syntax
// error, with reset (). nolexer.output was checked by hand.

#include "nolexer_parser.hpp"

#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

namespace outer::inner
{
    class [[cookcc::option (base = NoLexerParser, output = "nolexer_parser.hpp",
                            start = list)]] NoLexer
        : public NoLexerParser<NoLexer>
    {
    public:
        enum class [[cookcc::tokens]] Token { WORD };

        int yyLex ()
        {
            if (m_at == m_text.size ())
            {
                return 0;
            }
            char c = m_text[m_at++];
            return c >= 'a' && c <= 'z' ? yyTokenValue (Token::WORD) : c;
        }

        [[cookcc::rule (list, "WORD")]]
        long one () { return 1; }

        [[cookcc::rule (list, "list ',' WORD", args = 1)]]
        long more (long n)
        {
            std::cout << "list of " << n + 1 << "\n";
            return n + 1;
        }

        static int testMain (int, char**)
        {
            NoLexer parser;
            for (const char* text : {"a,b,c", "a,,", "x,y"})
            {
                parser.m_text = text;
                parser.m_at = 0;
                parser.reset ();
                int result = parser.yyParse ();
                std::cout << text << ": " << result << "\n";
            }
            return 0;
        }

    private:
        std::string m_text;
        std::size_t m_at = 0;
    };
}
