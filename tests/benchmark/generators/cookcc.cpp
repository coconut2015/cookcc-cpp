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
#include "cookcc_grammar.hpp"
#include "scan.hpp"

#include <fstream>
#include <string_view>

const bool HAS_MEMORY = true;

namespace
{
    template <class Input>
    Result
    scan (Input&& input)
    {
        const int first = Sql::yyTokenValue (Sql::Token::T1);
        Sql lexer;
        lexer.yySetInput (input);
        Result result;
        while (int token = lexer.yyLex ())
        {
            result.add (token - first + 1, lexer.yyLength ());
        }
        return result;
    }
}

Result
scanMemory (char* text, std::size_t size)
{
    return scan (std::string_view (text, size));
}

Result
scanFile (const char* path)
{
    std::ifstream in (path, std::ios::binary);
    return scan (in);
}
