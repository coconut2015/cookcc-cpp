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
// What each lexer of the comparison defines: <generator>.cpp includes the generated lexer and
// scans an input with it.
#pragma once

#include <cstddef>
#include <cstdint>

struct Result
{
    std::uint64_t tokens = 0;
    std::uint64_t hash = 0;

    /** Adds a token: the number of its rule, from 1, and its length. */
    void
    add (int rule, std::size_t length)
    {
        ++tokens;
        hash = (hash * 31 + static_cast<std::uint64_t> (rule)) * 31 + length;
    }
};

/** Whether the lexer can read from memory. */
extern const bool HAS_MEMORY;

/** Scans a text in memory. Two '\0' follow it. A lexer may change the text if it restores it. */
Result scanMemory (char* text, std::size_t size);

/** Scans a file in the way that is usual for the lexer. */
Result scanFile (const char* path);
