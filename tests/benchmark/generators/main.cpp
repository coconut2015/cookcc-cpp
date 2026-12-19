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
// Times one lexer: main memory|file <file> <passes>. Prints the time of the fastest pass in
// microseconds, the number of tokens, and a hash of their rules and lengths.
#include "scan.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

int
main (int argc, char** argv)
{
    bool memory = argc == 4 && std::strcmp (argv[1], "memory") == 0;
    if (argc != 4 || (!memory && std::strcmp (argv[1], "file") != 0))
    {
        std::fprintf (stderr, "usage: %s memory|file <file> <passes>\n", argv[0]);
        return 2;
    }
    if (memory && !HAS_MEMORY)
    {
        std::printf ("none\n");
        return 0;
    }
    // also when reading the file, so that it is in the cache of the system
    std::ifstream in (argv[2], std::ios::binary);
    std::string text (std::istreambuf_iterator<char> (in), {});
    if (text.empty ())
    {
        std::fprintf (stderr, "cannot read '%s'\n", argv[2]);
        return 1;
    }
    std::size_t size = text.size ();
    text.append (2, '\0');

    long long best = -1;
    Result result;
    for (int pass = std::atoi (argv[3]); pass > 0; --pass)
    {
        auto start = std::chrono::steady_clock::now ();
        result = memory ? scanMemory (&text[0], size) : scanFile (argv[2]);
        auto time = std::chrono::duration_cast<std::chrono::microseconds> (
                        std::chrono::steady_clock::now () - start)
                        .count ();
        if (best < 0 || time < best)
        {
            best = time;
        }
    }
    std::printf ("%lld %llu %016llx\n", best, static_cast<unsigned long long> (result.tokens),
                 static_cast<unsigned long long> (result.hash));
}
