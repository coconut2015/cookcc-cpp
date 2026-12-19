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
// flex's C++ scanner class. It reads from streams; LexerInput () is its way to read anything else.
#include "flexcxx_lexer.inc"
#include "scan.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>

const bool HAS_MEMORY = true;

namespace
{
    class MemoryLexer : public yyFlexLexer
    {
    public:
        MemoryLexer (const char* text, std::size_t size)
            : m_text (text)
            , m_left (size)
        {
        }

    protected:
        int
        LexerInput (char* buffer, int size) override
        {
            std::size_t count = std::min (m_left, static_cast<std::size_t> (size));
            std::memcpy (buffer, m_text, count);
            m_text += count;
            m_left -= count;
            return static_cast<int> (count);
        }

    private:
        const char* m_text;
        std::size_t m_left;
    };

    Result
    scan (yyFlexLexer& lexer)
    {
        Result result;
        while (int token = lexer.yylex ())
        {
            result.add (token, static_cast<std::size_t> (lexer.YYLeng ()));
        }
        return result;
    }
}

Result
scanMemory (char* text, std::size_t size)
{
    MemoryLexer lexer (text, size);
    return scan (lexer);
}

Result
scanFile (const char* path)
{
    std::ifstream in (path, std::ios::binary);
    yyFlexLexer lexer (&in);
    return scan (lexer);
}
