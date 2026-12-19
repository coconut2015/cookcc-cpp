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
// RE/flex. buffer () scans the text in place, without a copy.
#include "reflex_lexer.cpp"
#include "scan.hpp"

#include <cstdio>

const bool HAS_MEMORY = true;

namespace
{
    Result
    scan (SqlLexer& lexer)
    {
        Result result;
        while (int token = lexer.lex ())
        {
            result.add (token, lexer.size ());
        }
        return result;
    }
}

Result
scanMemory (char* text, std::size_t size)
{
    SqlLexer lexer;
    // the size counts the '\0' at the end
    lexer.buffer (text, size + 1);
    return scan (lexer);
}

Result
scanFile (const char* path)
{
    std::FILE* in = std::fopen (path, "rb");
    SqlLexer lexer (in);
    Result result = scan (lexer);
    std::fclose (in);
    return result;
}
