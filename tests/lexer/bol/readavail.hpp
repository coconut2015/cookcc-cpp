// A lexer that goes on after an exception from a stream finds the same tokens, also if the stream
// buffer has no buffer, says that more chars are available than it has at hand, or fails when it is
// asked how many are.

#include "readavail_lexer.hpp"
#include "run_error.hpp"

#include <string>

#define GRAMMAR_HAS_MAIN

/** Has no buffer, and throws once when it is asked how many chars are available. */
class UnbufferedBuffer : public std::streambuf
{
public:
    /**
     * @param   text
     *          the input.
     * @param   failAt
     *          the number of the call that fails, or -1.
     */
    UnbufferedBuffer (const std::string& text, int failAt) : m_text (text), m_failAt (failAt) {}

protected:
    std::streamsize showmanyc () override
    {
        if (m_calls++ == m_failAt)
        {
            throw std::runtime_error ("timeout");
        }
        return 0;
    }

    int_type underflow () override
    {
        if (m_pos == m_text.size ())
        {
            return traits_type::eof ();
        }
        return traits_type::to_int_type (m_text[m_pos]);
    }

    int_type uflow () override
    {
        int_type c = underflow ();
        if (m_pos < m_text.size ())
        {
            ++m_pos;
        }
        return c;
    }

private:
    std::string m_text;
    std::size_t m_pos = 0;
    int m_calls = 0;
    int m_failAt;
};

/** Has one char at a time at hand, but says how many are left. */
class PromisingBuffer : public FailingBuffer
{
public:
    using FailingBuffer::FailingBuffer;

protected:
    std::streamsize showmanyc () override { return remaining (); }
};

class [[cookcc::option (base = ReadAvailLexer, output = "readavail_lexer.hpp")]]
ReadAvail : public ReadAvailLexer<ReadAvail>
{
public:
    [[cookcc::lex ("^ab")]]
    void abAtBOL () { out += " BOL:ab"; }

    [[cookcc::lex ("^b")]]
    void bAtBOL () { out += " BOL:b"; }

    [[cookcc::lex (R"(.|\n)")]]
    void other () { out += yyText () == "\n" ? " NL" : " " + std::string (yyText ()); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    static int testMain (int, char**)
    {
        // the lexer asks once for each of the 4 chars
        for (int failAt = -1; failAt < 4; ++failAt)
        {
            run<UnbufferedBuffer> ("unbuffered", failAt);
        }
        for (int failAt = -1; failAt < 5; ++failAt)
        {
            run<PromisingBuffer> ("promising", failAt);
        }
        return 0;
    }

    std::string out;

private:
    template <class Buffer>
    static void run (const char* name, int failAt)
    {
        ReadAvail lexer;
        Buffer buffer ("ab\nb", failAt);
        std::cout << name << " " << failAt << ":" << runError (lexer, buffer) << "\n";
    }
};
