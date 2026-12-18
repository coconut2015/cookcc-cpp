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
#include "cookcc/xml.hpp"

namespace cookcc::xml
{
    const std::string*
    Element::attribute (std::string_view n) const
    {
        for (const auto& a : attributes)
        {
            if (a.first == n)
            {
                return &a.second;
            }
        }
        return nullptr;
    }

    namespace
    {
        struct ParseError
        {
            std::string message;
        };

        bool
        isNameChar (char c)
        {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                   c == '_' || c == '-' || c == '.' || c == ':' || (unsigned char)c >= 0x80;
        }

        bool
        isSpace (char c)
        {
            return c == ' ' || c == '\t' || c == '\n' || c == '\r';
        }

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

        class Parser
        {
        public:
            explicit Parser (std::string_view s)
                : m_s (s)
            {
            }

            void
            document (Element& root)
            {
                skipMisc ();
                if (!startsWith ("<"))
                {
                    fail ("expected the root element");
                }
                element (root);
                skipMisc ();
                if (m_i < m_s.size ())
                {
                    fail ("content after the root element");
                }
            }

            unsigned
            line () const
            {
                return m_line;
            }

        private:
            [[noreturn]] void
            fail (const std::string& message)
            {
                throw ParseError{message};
            }

            bool
            startsWith (std::string_view p) const
            {
                return m_s.substr (m_i, p.size ()) == p;
            }

            void
            advance (std::size_t n)
            {
                for (std::size_t k = 0; k < n && m_i < m_s.size (); ++k)
                {
                    if (m_s[m_i++] == '\n')
                    {
                        ++m_line;
                    }
                }
            }

            /** skips to just past the next "end" */
            void
            skipPast (std::string_view end, const char* what)
            {
                std::size_t j = m_s.find (end, m_i);
                if (j == std::string_view::npos)
                {
                    fail (std::string ("unterminated ") + what);
                }
                advance (j + end.size () - m_i);
            }

            void
            skipSpace ()
            {
                while (m_i < m_s.size () && isSpace (m_s[m_i]))
                {
                    advance (1);
                }
            }

            /** white space, comments, processing instructions and a DOCTYPE */
            void
            skipMisc ()
            {
                for (;;)
                {
                    skipSpace ();
                    if (startsWith ("<?"))
                    {
                        skipPast ("?>", "processing instruction");
                    }
                    else if (startsWith ("<!--"))
                    {
                        skipPast ("-->", "comment");
                    }
                    else if (startsWith ("<!DOCTYPE"))
                    {
                        if (m_s.find ('[', m_i) < m_s.find ('>', m_i))
                        {
                            fail ("a DOCTYPE with an internal subset is not supported");
                        }
                        skipPast (">", "DOCTYPE");
                    }
                    else
                    {
                        return;
                    }
                }
            }

            std::string
            name ()
            {
                std::size_t start = m_i;
                while (m_i < m_s.size () && isNameChar (m_s[m_i]))
                {
                    ++m_i;
                }
                if (m_i == start)
                {
                    fail ("expected a name");
                }
                return std::string (m_s.substr (start, m_i - start));
            }

            /** a reference after its '&', appended to out */
            void
            reference (std::string& out)
            {
                std::size_t semi = m_s.find (';', m_i);
                if (semi == std::string_view::npos || semi - m_i > 10)
                {
                    fail ("'&' that does not start a reference");
                }
                std::string_view ref = m_s.substr (m_i, semi - m_i);
                if (ref == "lt")
                {
                    out += '<';
                }
                else if (ref == "gt")
                {
                    out += '>';
                }
                else if (ref == "amp")
                {
                    out += '&';
                }
                else if (ref == "quot")
                {
                    out += '"';
                }
                else if (ref == "apos")
                {
                    out += '\'';
                }
                else if (ref.size () >= 2 && ref[0] == '#')
                {
                    bool hex = ref[1] == 'x';
                    std::string_view digits = ref.substr (hex ? 2 : 1);
                    unsigned long cp = 0;
                    if (digits.empty ())
                    {
                        fail ("bad character reference '&" + std::string (ref) + ";'");
                    }
                    for (char c : digits)
                    {
                        int d = (c >= '0' && c <= '9')          ? c - '0'
                                : (hex && c >= 'a' && c <= 'f') ? c - 'a' + 10
                                : (hex && c >= 'A' && c <= 'F') ? c - 'A' + 10
                                                                : -1;
                        if (d < 0 || cp > 0x10ffff)
                        {
                            fail ("bad character reference '&" + std::string (ref) + ";'");
                        }
                        cp = cp * (hex ? 16 : 10) + (unsigned long)d;
                    }
                    if (cp == 0 || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff))
                    {
                        fail ("bad character reference '&" + std::string (ref) + ";'");
                    }
                    appendUtf8 (out, cp);
                }
                else
                {
                    fail ("unknown entity '&" + std::string (ref) + ";'");
                }
                advance (semi + 1 - m_i);
            }

            void
            attributes (Element& e)
            {
                for (;;)
                {
                    skipSpace ();
                    if (m_i >= m_s.size ())
                    {
                        fail ("unterminated start tag <" + e.name + ">");
                    }
                    if (m_s[m_i] == '>' || m_s[m_i] == '/')
                    {
                        return;
                    }
                    std::string n = name ();
                    skipSpace ();
                    if (!startsWith ("="))
                    {
                        fail ("expected '=' after attribute " + n);
                    }
                    advance (1);
                    skipSpace ();
                    if (m_i >= m_s.size () || (m_s[m_i] != '"' && m_s[m_i] != '\''))
                    {
                        fail ("expected a quoted value for attribute " + n);
                    }
                    char quote = m_s[m_i];
                    advance (1);
                    std::string value;
                    for (;;)
                    {
                        if (m_i >= m_s.size ())
                        {
                            fail ("unterminated value of attribute " + n);
                        }
                        char c = m_s[m_i];
                        if (c == quote)
                        {
                            advance (1);
                            break;
                        }
                        if (c == '<')
                        {
                            fail ("'<' in the value of attribute " + n);
                        }
                        if (c == '&')
                        {
                            advance (1);
                            reference (value);
                        }
                        else if (c == '\r')
                        {
                            // a carriage return, alone or before a new line, is one space
                            value += ' ';
                            advance (startsWith ("\r\n") ? 2 : 1);
                        }
                        else
                        {
                            // white space in an attribute value is normalized to spaces
                            value += isSpace (c) ? ' ' : c;
                            advance (1);
                        }
                    }
                    if (e.attribute (n))
                    {
                        fail ("attribute " + n + " given twice");
                    }
                    e.attributes.emplace_back (std::move (n), std::move (value));
                }
            }

            void
            element (Element& e)
            {
                e.line = m_line;
                advance (1); // '<'
                e.name = name ();
                attributes (e);
                if (startsWith ("/>"))
                {
                    advance (2);
                    return;
                }
                advance (1); // '>'
                for (;;)
                {
                    if (m_i >= m_s.size ())
                    {
                        fail ("unterminated element <" + e.name + ">");
                    }
                    char c = m_s[m_i];
                    if (c == '&')
                    {
                        advance (1);
                        reference (e.text);
                    }
                    else if (c != '<')
                    {
                        // a carriage return, alone or before a new line, reads as a new line
                        if (c == '\r')
                        {
                            e.text += '\n';
                            advance (startsWith ("\r\n") ? 2 : 1);
                        }
                        else
                        {
                            e.text += c;
                            advance (1);
                        }
                    }
                    else if (startsWith ("</"))
                    {
                        advance (2);
                        std::string n = name ();
                        if (n != e.name)
                        {
                            fail ("</" + n + "> closes <" + e.name + ">");
                        }
                        skipSpace ();
                        if (!startsWith (">"))
                        {
                            fail ("expected '>' after </" + n);
                        }
                        advance (1);
                        return;
                    }
                    else if (startsWith ("<!--"))
                    {
                        skipPast ("-->", "comment");
                    }
                    else if (startsWith ("<![CDATA["))
                    {
                        advance (9);
                        std::size_t end = m_s.find ("]]>", m_i);
                        if (end == std::string_view::npos)
                        {
                            fail ("unterminated CDATA section");
                        }
                        // line ends are normalized in CDATA too
                        for (std::size_t k = m_i; k < end; ++k)
                        {
                            if (m_s[k] != '\r')
                            {
                                e.text += m_s[k];
                            }
                            else if (k + 1 >= end || m_s[k + 1] != '\n')
                            {
                                e.text += '\n';
                            }
                        }
                        advance (end + 3 - m_i);
                    }
                    else if (startsWith ("<?"))
                    {
                        skipPast ("?>", "processing instruction");
                    }
                    else
                    {
                        e.children.emplace_back ();
                        element (e.children.back ());
                    }
                }
            }

            std::string_view m_s;
            std::size_t m_i = 0;
            unsigned m_line = 1;
        };
    }

    std::string
    parse (std::string_view text, Element& root)
    {
        root = Element ();
        Parser p (text);
        try
        {
            p.document (root);
        }
        catch (const ParseError& e)
        {
            return "line " + std::to_string (p.line ()) + ": " + e.message;
        }
        return "";
    }
}
