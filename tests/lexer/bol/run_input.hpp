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
#include <sstream>
#include <string>
#include <string_view>

/**
 * Runs a lexer over a text, with several buffer sizes, from memory and from a stream, and prints
 * what it adds to its out member. The text before a token is no longer in a small buffer, and that
 * must not matter: a run that differs from the first one is printed as well.
 *
 * @tparam  Lexer
 *          the grammar class. It has a member "std::string out".
 * @param   input
 *          the text.
 */
template <class Lexer>
void
runInput (const std::string& input)
{
    std::string first;
    for (int run = 0; run < 12; ++run)
    {
        static constexpr std::size_t sizes[] = {4096, 1, 2, 3, 5, 7};
        std::size_t size = sizes[run / 2];
        bool memory = run % 2 == 0;
        std::istringstream stream (input);
        Lexer lexer;
        lexer.yySetBufferSize (size);
        if (memory)
        {
            lexer.yySetInput (std::string_view (input));
        }
        else
        {
            lexer.yySetInput (stream);
        }
        // an action can return before the end
        while (lexer.yyLex () != 0)
        {
        }
        if (run == 0)
        {
            first = lexer.out;
            for (char c : input)
            {
                std::cout << (c == '\n' ? "\\n" : std::string (1, c));
            }
            std::cout << " ->" << first << "\n";
        }
        else if (lexer.out != first)
        {
            std::cout << "  buffer " << size << (memory ? "" : ", stream") << ":" << lexer.out
                      << "\n";
        }
    }
}
