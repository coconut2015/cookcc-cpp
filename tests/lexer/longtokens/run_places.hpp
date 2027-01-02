// Tokens of 0 to 18 chars that end in different ways, for buffers of 1 to 12 chars, so that a token
// ends, and the buffer ends, at each place of the scanning loop. The tokens expected are those of
// the rules, matched here without a DFA.
#pragma once

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <streambuf>
#include <string>
#include <string_view>
#include <utility>

/** The end of the token that starts at pos, and its kind, by the rules of places.hpp. */
inline std::size_t
expectToken (const std::string& text, std::size_t pos, bool lineMode, char& kind)
{
    auto lower = [&] (std::size_t i)
    {
        return i < text.size () && text[i] >= 'a' && text[i] <= 'z';
    };
    auto pair = [&] (std::size_t i)
    {
        return i + 1 < text.size () && text[i] >= 'A' && text[i] <= 'Z' && text[i + 1] >= '0' &&
               text[i + 1] <= '9';
    };
    std::size_t end = pos;
    if (lower (pos))
    {
        kind = 'n';
        while (lower (end))
        {
            ++end;
        }
    }
    else if (pair (pos))
    {
        kind = 'p';
        while (pair (end))
        {
            end += 2;
        }
    }
    else if (text[pos] == '#')
    {
        kind = 't';
        end = std::min (text.find ('!', pos), text.size ());
        if (lineMode)
        {
            // the newline is a part of the token, and its last char
            std::size_t newline = text.find ('\n', pos);
            if (newline != std::string::npos && newline < end)
            {
                end = newline + 1;
            }
        }
    }
    else
    {
        kind = 'o';
        end = pos + 1;
    }
    return end;
}

/** The tokens of a text, each as its kind and its length. */
inline std::string
expectTokens (const std::string& text, bool lineMode)
{
    std::string out;
    for (std::size_t pos = 0; pos < text.size ();)
    {
        char kind = 0;
        std::size_t end = expectToken (text, pos, lineMode, kind);
        out += kind + std::to_string (end - pos) + " ";
        pos = end;
    }
    return out;
}

/** Gives its text at once, and counts how often it is asked for more after that. */
class OneLineBuffer : public std::streambuf
{
public:
    explicit OneLineBuffer (std::string text)
        : m_text (std::move (text))
    {
        setg (m_text.data (), m_text.data (), m_text.data () + m_text.size ());
    }

    int asked = 0;

protected:
    int_type
    underflow () override
    {
        ++asked;
        return traits_type::eof ();
    }

private:
    std::string m_text;
};

/** Runs the lexer on all texts, and prints the first differences and the number of texts. */
template <class Lexer>
int
runPlaces (bool lineMode)
{
    int count = 0;
    int bad = 0;
    for (std::size_t length = 0; length <= 18; ++length)
    {
        std::string pairs;
        std::string bytes = "#";
        for (std::size_t i = 0; i < length; ++i)
        {
            pairs += "A1"[i % 2];
            bytes += std::string_view ("\xff\0x", 3)[i % 3];
        }
        for (const std::string& head : {std::string (length, 'a'), pairs, bytes})
        {
            for (const char* tail : {"", " ", "\n", "!", "\n!", "\nab\n"})
            {
                const std::string text = head + tail;
                const std::string expected = expectTokens (text, lineMode);
                // 0 is from memory
                for (std::size_t size = 0; size <= 12; ++size)
                {
                    Lexer lexer;
                    std::istringstream in (text);
                    if (size == 0)
                    {
                        lexer.yySetInput (std::string_view (text));
                    }
                    else
                    {
                        lexer.yySetBufferSize (size);
                        lexer.yySetInput (in);
                    }
                    lexer.yyLex ();
                    ++count;
                    if (lexer.out != expected && ++bad <= 5)
                    {
                        std::cout << "length " << length << ", buffer " << size << ": " << lexer.out
                                  << "and not " << expected << "\n";
                    }
                }
            }
        }
    }
    std::cout << count << " texts, " << bad << " wrong\n";

    // for interactive input: how often the lexer asks for more before the action of a token that
    // has a newline at its end, with and without chars after it
    int lines = 0;
    int asked = 0;
    for (std::size_t length = 0; length <= 18; ++length)
    {
        for (const char* tail : {"\n", "\nabc"})
        {
            for (std::size_t size = 1; size <= 24; ++size)
            {
                OneLineBuffer buffer ("#" + std::string (length, 'x') + tail);
                std::istream in (&buffer);
                Lexer lexer;
                lexer.yySetBufferSize (size);
                lexer.yySetInput (in);
                lexer.asked = &buffer.asked;
                lexer.yyLex ();
                ++lines;
                asked += lexer.askedBefore > 0;
            }
        }
    }
    std::cout << "asked for more in " << asked << " of " << lines << " lines\n";
    return 0;
}
