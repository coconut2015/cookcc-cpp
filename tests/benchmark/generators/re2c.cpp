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
// re2c writes only the matching; the buffer for files is written by hand, as its manual shows.
#include "scan.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
    struct Text
    {
        const unsigned char* token;
        const unsigned char* cursor;
        const unsigned char* marker;
        const unsigned char* limit;
    };

    struct File
    {
        static const std::size_t SIZE = 16384;

        std::FILE* in;
        unsigned char* token = buffer + SIZE;
        unsigned char* cursor = token;
        unsigned char* marker = token;
        unsigned char* limit = token;
        bool eof = false;
        unsigned char buffer[SIZE + 1];

        // moves the token to the start of the buffer and reads more: 0, or 1 if there is none
        int
        fill ()
        {
            if (eof)
            {
                return 1;
            }
            std::size_t shift = static_cast<std::size_t> (token - buffer);
            if (shift == 0)
            {
                // a token longer than the buffer; the inputs have none
                std::abort ();
            }
            std::memmove (buffer, token, static_cast<std::size_t> (limit - token));
            cursor -= shift;
            marker -= shift;
            limit -= shift;
            token = buffer;
            limit += std::fread (limit, 1, static_cast<std::size_t> (buffer + SIZE - limit), in);
            *limit = 0;
            eof = limit < buffer + SIZE;
            return 0;
        }
    };
}

// int lex (Text&) and int lex (File&)
#include "re2c_lexer.inc"

const bool HAS_MEMORY = true;

namespace
{
    template <class Input>
    Result
    scan (Input& in)
    {
        Result result;
        while (int token = lex (in))
        {
            result.add (token, static_cast<std::size_t> (in.cursor - in.token));
        }
        return result;
    }
}

Result
scanMemory (char* text, std::size_t size)
{
    const unsigned char* start = reinterpret_cast<const unsigned char*> (text);
    Text in = {start, start, start, start + size};
    return scan (in);
}

Result
scanFile (const char* path)
{
    File in;
    in.in = std::fopen (path, "rb");
    *in.limit = 0;
    Result result = scan (in);
    std::fclose (in.in);
    return result;
}
