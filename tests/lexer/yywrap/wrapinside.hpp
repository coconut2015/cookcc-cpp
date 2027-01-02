// yyWrap () that changes the input in the middle of a token, so that the buffer has fewer chars than
// the token had so far. The lexer reads that many chars before it goes on with the token.

#include "wrapinside_lexer.hpp"

#include <iostream>
#include <streambuf>
#include <string>
#include <utility>

#define GRAMMAR_HAS_MAIN

/** Gives one char at a time. */
class OneCharBuffer : public std::streambuf
{
public:
    explicit OneCharBuffer (std::string text) : m_text (std::move (text)) {}

protected:
    int_type underflow () override
    {
        if (m_pos == m_text.size ())
        {
            return traits_type::eof ();
        }
        char* next = m_text.data () + m_pos++;
        setg (next, next, next + 1);
        return traits_type::to_int_type (*next);
    }

private:
    std::string m_text;
    std::size_t m_pos = 0;
};

class [[cookcc::option (base = WrapInsideLexer, output = "wrapinside_lexer.hpp", yywrap = true)]]
WrapInside : public WrapInsideLexer<WrapInside>
{
public:
    [[cookcc::lex ("[^!]+")]]
    void text () { std::cout << " " << yyText (); }

    [[cookcc::lex ("!")]]
    void end () { std::cout << " !"; }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    bool yyWrap ()
    {
        if (!wrapped)
        {
            wrapped = true;
            if (push)
            {
                yyPushInput (next);
            }
            else
            {
                yyResetBuffer ();
                yySetBufferSize (1);
                yySetInput (std::string_view ("bcdefghijk!"));
            }
            return false;
        }
        if (yyInputStackSize () > 0)
        {
            yyPopInput ();
            return false;
        }
        return true;
    }

    static int testMain (int, char**)
    {
        for (bool push : {true, false})
        {
            // 0 to 9 chars of the token are matched when yyWrap () is called
            for (std::size_t length = 0; length <= 9; ++length)
            {
                OneCharBuffer chars ("bcdefghijk!");
                std::istream next (&chars);
                WrapInside lexer (next);
                lexer.push = push;
                const std::string first (length, 'a');
                lexer.yySetInput (std::string_view (first));
                std::cout << (push ? "push " : "reset ") << length << ":";
                lexer.yyLex ();
                std::cout << "\n";
            }
        }
        return 0;
    }

    explicit WrapInside (std::istream& in) : next (in) {}

    std::istream& next;
    bool push = false;
    bool wrapped = false;
};
