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
// Times the SQL lexer: bench short|long|<file> <passes>. Prints the time of the fastest pass in
// microseconds, and a hash of the token lengths.
#include "sql.hpp"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    const std::vector<std::string> SHORT_WORDS = {
        "select",     "from",  "where",   "customer_name",
        "orders",     "id",    "=",       "<>",
        "'it''s ok'", "12345", "3.14e10", "-- a comment here\n",
        "\n",         "  ",    "group",   "by",
        "x1",         "(",     ")",       ","};

    const std::vector<std::string> LONG_WORDS = {
        "-- this is a rather long comment line that goes on and on for quite a while to stress the "
        "inner loop\n",
        "a_very_long_identifier_name_for_testing_purposes_only_xxxxxxxxxxxxxxxx",
        "'a long string literal with many characters inside it and ''escaped'' quotes'",
        "                                        "};

    std::string
    makeInput (const std::string& kind)
    {
        if (kind != "short" && kind != "long")
        {
            std::ifstream in (kind, std::ios::binary);
            return std::string (std::istreambuf_iterator<char> (in), {});
        }
        const std::vector<std::string>& words = kind == "long" ? LONG_WORDS : SHORT_WORDS;
        std::string text;
        std::mt19937 random (42);
        while (text.size () < 32u * 1024 * 1024)
        {
            text += words[random () % words.size ()];
            text += ' ';
        }
        return text;
    }

    template <class L>
    auto
    setText (L& lexer, std::string_view text, int) -> decltype (lexer.yySetInput (text), void ())
    {
        lexer.yySetInput (text);
    }

    // for a tool from before the function got its prefix
    template <class L>
    void
    setText (L& lexer, std::string_view text, long)
    {
        lexer.setInput (text);
    }
}

int
main (int argc, char** argv)
{
    if (argc != 3)
    {
        std::fprintf (stderr, "usage: bench short|long|<file> <passes>\n");
        return 2;
    }
    const std::string text = makeInput (argv[1]);
    if (text.empty ())
    {
        std::fprintf (stderr, "cannot read '%s'\n", argv[1]);
        return 1;
    }
    long long best = -1;
    std::uint64_t hash = 0;
    for (int pass = std::atoi (argv[2]); pass > 0; --pass)
    {
        auto start = std::chrono::steady_clock::now ();
        Sql lexer;
        setText (lexer, text, 0);
        hash = 0;
        while (lexer.yyLex () != 0)
        {
            hash = hash * 31 + lexer.yyLength ();
        }
        auto time = std::chrono::duration_cast<std::chrono::microseconds> (
                        std::chrono::steady_clock::now () - start)
                        .count ();
        if (best < 0 || time < best)
        {
            best = time;
        }
    }
    std::printf ("%lld %016llx\n", best, static_cast<unsigned long long> (hash));
}
