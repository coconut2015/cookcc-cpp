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
// flex's C scanner. yy_scan_buffer () scans the text in place, without a copy.
#include "flex_lexer.inc"
#include "scan.hpp"

#include <cstdio>

const bool HAS_MEMORY = true;

namespace
{
    Result
    scan ()
    {
        Result result;
        while (int token = yylex ())
        {
            result.add (token, static_cast<std::size_t> (yyleng));
        }
        return result;
    }
}

Result
scanMemory (char* text, std::size_t size)
{
    YY_BUFFER_STATE buffer = yy_scan_buffer (text, size + 2);
    Result result = scan ();
    yy_delete_buffer (buffer);
    return result;
}

Result
scanFile (const char* path)
{
    yyin = std::fopen (path, "rb");
    yyrestart (yyin);
    Result result = scan ();
    std::fclose (yyin);
    return result;
}
