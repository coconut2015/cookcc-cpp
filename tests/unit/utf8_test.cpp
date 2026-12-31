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
#include "model/utf8.hpp"

#include <doctest.h>

#include <string>

using namespace cookcc;

namespace
{
    /** the length and the code point at the start of a text, or "none" */
    std::string
    decode (const std::string& text)
    {
        unsigned long cp = 0;
        std::size_t length = decodeUtf8 (text, 0, cp);
        return length == 0 ? "none" : std::to_string (length) + " " + std::to_string (cp);
    }
}

TEST_CASE ("decodeUtf8: the first and the last character of each length")
{
    CHECK (decode (std::string (1, '\0')) == "1 0");
    CHECK (decode ("\x7F") == "1 127");
    CHECK (decode ("\xC2\x80") == "2 128");
    CHECK (decode ("\xDF\xBF") == "2 2047");
    CHECK (decode ("\xE0\xA0\x80") == "3 2048");
    CHECK (decode ("\xED\x9F\xBF") == "3 55295");
    CHECK (decode ("\xEE\x80\x80") == "3 57344");
    CHECK (decode ("\xEF\xBF\xBF") == "3 65535");
    CHECK (decode ("\xF0\x90\x80\x80") == "4 65536");
    CHECK (decode ("\xF4\x8F\xBF\xBF") == "4 1114111");
}

TEST_CASE ("decodeUtf8: bytes that are not a character")
{
    // inside a character, and never used
    for (const char* text : {"\x80", "\xBF", "\xC0\x80", "\xC1\xBF", "\xF5\x80\x80\x80", "\xFF"})
    {
        CHECK (decode (text) == "none");
    }
    // longer than needed, by one character
    CHECK (decode ("\xE0\x9F\xBF") == "none");
    CHECK (decode ("\xF0\x8F\xBF\xBF") == "none");
    // the first and the last half of a surrogate pair, and the first one above U+10FFFF
    CHECK (decode ("\xED\xA0\x80") == "none");
    CHECK (decode ("\xED\xBF\xBF") == "none");
    CHECK (decode ("\xF4\x90\x80\x80") == "none");
    // cut off by the end, or by another character
    for (const char* text :
         {"\xC3", "\xE4\xB8", "\xF0\x9F\x98", "\xC3z", "\xE4\xB8z", "\xF0\x9F\x98z", "\xE4z\xAD"})
    {
        CHECK (decode (text) == "none");
    }
}

TEST_CASE ("decodeUtf8: a place inside the text")
{
    unsigned long cp = 0;
    CHECK (decodeUtf8 ("a\xC3\xA9z", 1, cp) == 2);
    CHECK (cp == 0xE9);
    CHECK (decodeUtf8 ("a\xC3\xA9z", 2, cp) == 0);
}
