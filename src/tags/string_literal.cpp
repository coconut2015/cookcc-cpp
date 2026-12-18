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
#include "tags/tag.hpp"

namespace cookcc::tags
{
    namespace
    {
        void
        appendUtf8 (std::string& out, unsigned long cp)
        {
            if (cp < 0x80)
            {
                out += (char)cp;
            }
            else if (cp < 0x800)
            {
                out += (char)(0xc0 | (cp >> 6));
                out += (char)(0x80 | (cp & 0x3f));
            }
            else if (cp < 0x10000)
            {
                out += (char)(0xe0 | (cp >> 12));
                out += (char)(0x80 | ((cp >> 6) & 0x3f));
                out += (char)(0x80 | (cp & 0x3f));
            }
            else
            {
                out += (char)(0xf0 | (cp >> 18));
                out += (char)(0x80 | ((cp >> 12) & 0x3f));
                out += (char)(0x80 | ((cp >> 6) & 0x3f));
                out += (char)(0x80 | (cp & 0x3f));
            }
        }

        int
        hexDigit (char c)
        {
            if (c >= '0' && c <= '9')
            {
                return c - '0';
            }
            if (c >= 'a' && c <= 'f')
            {
                return c - 'a' + 10;
            }
            if (c >= 'A' && c <= 'F')
            {
                return c - 'A' + 10;
            }
            return -1;
        }
    }

    std::string
    decodeStringLiteral (std::string_view s, std::string& out)
    {
        out.clear ();
        if (s.size () >= 2 && s[0] == 'u' && s[1] == '8')
        {
            s.remove_prefix (2);
        }
        else if (!s.empty () && (s[0] == 'L' || s[0] == 'u' || s[0] == 'U'))
        {
            return "only ordinary and u8 string literals can be used";
        }

        if (!s.empty () && s[0] == 'R')
        {
            // R"delim(...)delim"
            std::size_t open = s.find ('(');
            if (s.size () < 2 || s[1] != '"' || open == std::string_view::npos)
            {
                return "malformed raw string literal";
            }
            std::string_view delim = s.substr (2, open - 2);
            std::string closing = ")" + std::string (delim) + "\"";
            if (s.size () < open + 1 + closing.size () ||
                s.substr (s.size () - closing.size ()) != closing)
            {
                return "a string literal cannot have a suffix";
            }
            out = std::string (s.substr (open + 1, s.size () - open - 1 - closing.size ()));
            return "";
        }

        if (s.size () < 2 || s[0] != '"')
        {
            return "malformed string literal";
        }
        if (s.back () != '"')
        {
            return "a string literal cannot have a suffix";
        }
        s = s.substr (1, s.size () - 2);
        for (std::size_t i = 0; i < s.size (); ++i)
        {
            char c = s[i];
            if (c != '\\')
            {
                out += c;
                continue;
            }
            if (++i >= s.size ())
            {
                return "malformed string literal";
            }
            c = s[i];
            switch (c)
            {
                case 'n':
                    out += '\n';
                    break;
                case 't':
                    out += '\t';
                    break;
                case 'r':
                    out += '\r';
                    break;
                case 'a':
                    out += '\a';
                    break;
                case 'b':
                    out += '\b';
                    break;
                case 'f':
                    out += '\f';
                    break;
                case 'v':
                    out += '\v';
                    break;
                case '\\':
                case '"':
                case '\'':
                case '?':
                    out += c;
                    break;
                case 'x':
                {
                    unsigned long v = 0;
                    std::size_t n = 0;
                    while (i + 1 < s.size () && hexDigit (s[i + 1]) >= 0)
                    {
                        v = v * 16 + (unsigned long)hexDigit (s[++i]);
                        ++n;
                    }
                    if (n == 0 || v > 0xff)
                    {
                        return "bad \\x escape sequence";
                    }
                    out += (char)v;
                    break;
                }
                case 'u':
                case 'U':
                {
                    std::size_t n = c == 'u' ? 4 : 8;
                    unsigned long v = 0;
                    for (std::size_t k = 0; k < n; ++k)
                    {
                        if (i + 1 >= s.size () || hexDigit (s[i + 1]) < 0)
                        {
                            return "bad universal character name";
                        }
                        v = v * 16 + (unsigned long)hexDigit (s[++i]);
                    }
                    if (v > 0x10ffff || (v >= 0xd800 && v <= 0xdfff))
                    {
                        return "bad universal character name";
                    }
                    appendUtf8 (out, v);
                    break;
                }
                default:
                    if (c >= '0' && c <= '7')
                    {
                        unsigned v = (unsigned)(c - '0');
                        for (int k = 0;
                             k < 2 && i + 1 < s.size () && s[i + 1] >= '0' && s[i + 1] <= '7'; ++k)
                        {
                            v = v * 8 + (unsigned)(s[++i] - '0');
                        }
                        if (v > 0xff)
                        {
                            return "bad octal escape sequence";
                        }
                        out += (char)v;
                        break;
                    }
                    return std::string ("unknown escape sequence '\\") + c + "'";
            }
        }
        return "";
    }
}
