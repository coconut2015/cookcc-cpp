/*
 * Copyright (c) 2026, Heng Yuan
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#pragma once

#include <iostream>
#include <istream>
#include <stdexcept>
#include <streambuf>
#include <string>

/** Gives one char at a time, and throws once before the one at a place, like a timeout. */
class FailingBuffer : public std::streambuf
{
public:
    /**
     * @param   text
     *          the input.
     * @param   failAt
     *          the place, or -1 for an input that does not fail.
     */
    FailingBuffer (const std::string& text, int failAt)
        : m_text (text)
        , m_failAt (failAt)
    {
    }

protected:
    int_type
    underflow () override
    {
        if (static_cast<int> (m_pos) == m_failAt)
        {
            m_failAt = -1;
            throw std::runtime_error ("timeout");
        }
        if (m_pos == m_text.size ())
        {
            return traits_type::eof ();
        }
        m_char = m_text[m_pos++];
        setg (&m_char, &m_char, &m_char + 1);
        return traits_type::to_int_type (m_char);
    }

    /**
     * @return  the number of chars that underflow () has still to give.
     */
    std::streamsize
    remaining () const
    {
        return static_cast<std::streamsize> (m_text.size () - m_pos);
    }

private:
    std::string m_text;
    std::size_t m_pos = 0;
    int m_failAt;
    char m_char = 0;
};

/** Writes a text with its new lines and NULs visible. */
inline void
printText (const std::string& text)
{
    for (char c : text)
    {
        std::cout << (c == '\n' ? "\\n" : c == '\0' ? "\\0" : std::string (1, c));
    }
}

/**
 * Runs a lexer to the end of an input, and calls yyLex () again after each exception.
 *
 * @tparam  Lexer
 *          the grammar class. It has a member "std::string out".
 * @param   lexer
 *          the lexer.
 * @param   buffer
 *          the input.
 * @return  what the lexer added to its out member, and the number of exceptions.
 */
template <class Lexer>
std::string
runError (Lexer& lexer, std::streambuf& buffer)
{
    std::istream stream (&buffer);
    lexer.yySetInput (stream);
    int errors = 0;
    for (;;)
    {
        try
        {
            if (lexer.yyLex () == 0)
            {
                return lexer.out + " (errors: " + std::to_string (errors) + ")";
            }
        }
        catch (const std::runtime_error&)
        {
            ++errors;
        }
    }
}

/**
 * Runs a lexer over a text that fails once.
 *
 * @tparam  Lexer
 *          the grammar class. It has a member "std::string out".
 * @param   lexer
 *          the lexer.
 * @param   text
 *          the input.
 * @param   failAt
 *          where the input fails once, or -1.
 * @return  what the lexer added to its out member, and the number of exceptions.
 */
template <class Lexer>
std::string
runError (Lexer& lexer, const std::string& text, int failAt)
{
    FailingBuffer buffer (text, failAt);
    return runError (lexer, buffer);
}
