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

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

/**
 * The input of a lexer test, from the command line: <input> [<buffer size> [mem]]. A buffer size
 * other than 0 goes to yySetBufferSize (); "mem" reads the whole file first and gives it to
 * yySetInput () as a std::string_view.
 */
class DriverInput
{
public:
    DriverInput (int argc, char** argv)
        : m_in (argv[1], std::ios::binary)
    {
        if (argc > 2)
        {
            m_bufferSize = std::atoi (argv[2]);
        }
        if (argc > 3 && std::string_view (argv[3]) == "mem")
        {
            m_text.assign (std::istreambuf_iterator<char> (m_in),
                           std::istreambuf_iterator<char> ());
            m_memory = true;
        }
    }

    bool
    ok () const
    {
        return m_memory || static_cast<bool> (m_in);
    }

    template <class Lexer>
    void
    setUp (Lexer& lexer)
    {
        if (m_bufferSize > 0)
        {
            lexer.yySetBufferSize (static_cast<std::size_t> (m_bufferSize));
        }
        if (m_memory)
        {
            lexer.yySetInput (std::string_view (m_text));
        }
        else
        {
            lexer.yySetInput (m_in);
        }
    }

private:
    std::ifstream m_in;
    std::string m_text;
    int m_bufferSize = 0;
    bool m_memory = false;
};
