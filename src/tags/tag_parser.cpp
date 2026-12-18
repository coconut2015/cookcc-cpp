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
        bool
        isPunct (const Token& t, const char* s)
        {
            return t.kind == TokenKind::Punctuation && t.text == s;
        }

        bool
        isOpen (const Token& t)
        {
            return isPunct (t, "(") || isPunct (t, "[") || isPunct (t, "{");
        }

        bool
        isClose (const Token& t)
        {
            return isPunct (t, ")") || isPunct (t, "]") || isPunct (t, "}");
        }

        bool
        isName (const Token& t)
        {
            return t.kind == TokenKind::Identifier || t.kind == TokenKind::Keyword;
        }

        // The prefix of a literal before its first quote, if the literal is a string (quote '"')
        // or a character (quote '\'') literal.
        bool
        literalPrefix (const Token& t, char quote, std::string& prefix)
        {
            if (t.kind != TokenKind::Literal)
            {
                return false;
            }
            std::size_t q = t.text.find_first_of ("\"'");
            if (q == std::string::npos || t.text[q] != quote)
            {
                return false;
            }
            prefix = t.text.substr (0, q);
            return true;
        }

        bool
        isStringLiteral (const Token& t)
        {
            std::string prefix;
            if (!literalPrefix (t, '"', prefix))
            {
                return false;
            }
            for (const char* p : {"", "u8", "u", "U", "L", "R", "u8R", "uR", "UR", "LR"})
            {
                if (prefix == p)
                {
                    return true;
                }
            }
            return false;
        }

        bool
        isCharLiteral (const Token& t)
        {
            std::string prefix;
            return literalPrefix (t, '\'', prefix) &&
                   (prefix.empty () || prefix == "u8" || prefix == "u" || prefix == "U" ||
                    prefix == "L");
        }

        /**
         * The tokens of one attribute group without comments, and the parsing of its pieces.
         */
        class GroupParser
        {
        public:
            GroupParser (const std::vector<Token>& tokens, std::size_t begin, std::size_t end,
                         Diagnostics& diags)
                : m_diags (diags)
            {
                for (std::size_t i = begin; i < end; ++i)
                {
                    if (tokens[i].kind != TokenKind::Comment)
                    {
                        m_t.push_back (&tokens[i]);
                    }
                }
            }

            std::vector<Tag>
            parse ()
            {
                std::vector<Tag> tags;
                std::size_t n = m_t.size ();
                if (n < 4)
                {
                    return tags;
                }
                std::size_t i = 2;
                std::size_t last = n - 2;

                // [[using ns: ...]]
                std::string usingNs;
                const SourcePos* usingPos = nullptr;
                if (i + 2 < last && m_t[i]->text == "using" && isName (*m_t[i + 1]) &&
                    isPunct (*m_t[i + 2], ":"))
                {
                    usingNs = m_t[i + 1]->text;
                    usingPos = &m_t[i + 1]->pos;
                    i += 3;
                }

                while (i < last)
                {
                    if (isPunct (*m_t[i], ","))
                    {
                        ++i;
                        continue;
                    }
                    if (!isName (*m_t[i]))
                    {
                        m_diags.error (m_t[i]->pos,
                                       "expected an attribute name, found '" + m_t[i]->text + "'");
                        i = skipToComma (i, last);
                        continue;
                    }
                    std::string ns = usingNs;
                    const SourcePos* scopePos = usingPos;
                    const Token* name = m_t[i];
                    if (i + 2 < last && isPunct (*m_t[i + 1], "::") && isName (*m_t[i + 2]))
                    {
                        ns = m_t[i]->text;
                        scopePos = &m_t[i]->pos;
                        name = m_t[i + 2];
                        i += 3;
                    }
                    else
                    {
                        ++i;
                    }

                    std::size_t argOpen = 0, argClose = 0;
                    bool hasParens = false;
                    if (i < last && isPunct (*m_t[i], "("))
                    {
                        argOpen = i;
                        argClose = matching (i, last);
                        if (argClose == 0)
                        {
                            m_diags.error (m_t[i]->pos, "unbalanced '(' in the attribute");
                            return tags;
                        }
                        hasParens = true;
                        i = argClose + 1;
                    }

                    if (ns == "cookcc")
                    {
                        Tag tag;
                        tag.name = name->text;
                        tag.pos = name->pos;
                        tag.scopePos = scopePos ? *scopePos : name->pos;
                        tag.hasParens = hasParens;
                        if (hasParens)
                        {
                            unsigned errors = m_diags.errorCount ();
                            parseArguments (argOpen + 1, argClose, tag.args);
                            tag.bad = m_diags.errorCount () != errors;
                        }
                        tags.push_back (std::move (tag));
                    }

                    if (i < last && isPunct (*m_t[i], "..."))
                    {
                        ++i;
                    }
                    if (i < last && !isPunct (*m_t[i], ","))
                    {
                        m_diags.error (m_t[i]->pos,
                                       "expected ',' or ']]' after the attribute, found '" +
                                           m_t[i]->text + "'");
                        i = skipToComma (i, last);
                    }
                }
                return tags;
            }

        private:
            // Index of the bracket that closes the one at i, before end; 0 if none.
            std::size_t
            matching (std::size_t i, std::size_t end) const
            {
                int depth = 0;
                for (std::size_t j = i; j < end; ++j)
                {
                    if (isOpen (*m_t[j]))
                    {
                        ++depth;
                    }
                    else if (isClose (*m_t[j]) && --depth == 0)
                    {
                        return j;
                    }
                }
                return 0;
            }

            std::size_t
            skipToComma (std::size_t i, std::size_t end) const
            {
                int depth = 0;
                for (; i < end; ++i)
                {
                    if (isOpen (*m_t[i]))
                    {
                        ++depth;
                    }
                    else if (isClose (*m_t[i]))
                    {
                        --depth;
                    }
                    else if (depth == 0 && isPunct (*m_t[i], ","))
                    {
                        return i;
                    }
                }
                return end;
            }

            // Splits [begin, end) at the commas outside brackets.
            std::vector<std::pair<std::size_t, std::size_t>>
            split (std::size_t begin, std::size_t end) const
            {
                std::vector<std::pair<std::size_t, std::size_t>> pieces;
                if (begin == end)
                {
                    return pieces;
                }
                std::size_t start = begin;
                int depth = 0;
                for (std::size_t j = begin; j < end; ++j)
                {
                    if (isOpen (*m_t[j]))
                    {
                        ++depth;
                    }
                    else if (isClose (*m_t[j]))
                    {
                        --depth;
                    }
                    else if (depth == 0 && isPunct (*m_t[j], ","))
                    {
                        pieces.emplace_back (start, j);
                        start = j + 1;
                    }
                }
                pieces.emplace_back (start, end);
                return pieces;
            }

            void
            parseArguments (std::size_t begin, std::size_t end, std::vector<Argument>& args)
            {
                for (auto [a, b] : split (begin, end))
                {
                    if (a == b)
                    {
                        m_diags.error (m_t[a < m_t.size () ? a : begin]->pos, "empty argument");
                        continue;
                    }
                    Argument arg;
                    if (b - a >= 2 && m_t[a]->kind == TokenKind::Identifier &&
                        isPunct (*m_t[a + 1], "="))
                    {
                        arg.name = m_t[a]->text;
                        arg.namePos = m_t[a]->pos;
                        a += 2;
                        if (a == b)
                        {
                            m_diags.error (m_t[a - 1]->pos,
                                           "missing value after '" + arg.name + " ='");
                            continue;
                        }
                    }
                    if (parseValue (a, b, arg.value))
                    {
                        args.push_back (std::move (arg));
                    }
                }
            }

            bool
            parseValue (std::size_t a, std::size_t b, Value& v)
            {
                const Token& first = *m_t[a];
                v.pos = first.pos;
                std::size_t next = a + 1;

                if (isStringLiteral (first))
                {
                    v.kind = Value::Kind::String;
                    next = a;
                    while (next < b && isStringLiteral (*m_t[next]))
                    {
                        std::string text;
                        std::string error = decodeStringLiteral (m_t[next]->text, text);
                        if (!error.empty ())
                        {
                            m_diags.error (m_t[next]->pos, error);
                            return false;
                        }
                        v.text += text;
                        v.pieces.push_back ({m_t[next]->pos, m_t[next]->text});
                        ++next;
                    }
                }
                else if (isPunct (first, "("))
                {
                    v.kind = Value::Kind::List;
                    std::size_t close = matching (a, b);
                    if (close == 0)
                    {
                        m_diags.error (first.pos, "unbalanced '('");
                        return false;
                    }
                    for (auto [c, d] : split (a + 1, close))
                    {
                        if (c == d)
                        {
                            m_diags.error (m_t[c]->pos, "empty item in the list");
                            return false;
                        }
                        Value item;
                        if (!parseValue (c, d, item))
                        {
                            return false;
                        }
                        v.items.push_back (std::move (item));
                    }
                    next = close + 1;
                }
                else if (isCharLiteral (first))
                {
                    v.kind = Value::Kind::Char;
                    v.text = first.text;
                }
                else if (first.kind == TokenKind::Literal)
                {
                    v.kind = Value::Kind::Integer;
                    v.text = first.text;
                    v.integer = 0;
                    for (char c : first.text)
                    {
                        if (c < '0' || c > '9' || v.integer > 100000000)
                        {
                            m_diags.error (
                                first.pos,
                                "expected a string, a name or a decimal number, found '" +
                                    first.text + "'");
                            return false;
                        }
                        v.integer = v.integer * 10 + (c - '0');
                    }
                }
                else if (isName (first) || isPunct (first, "::") || isPunct (first, "$"))
                {
                    // a name, a qualified name (Token::INTEGER) or $
                    v.kind = Value::Kind::Identifier;
                    next = a;
                    bool wantName = true;
                    while (next < b)
                    {
                        const Token& t = *m_t[next];
                        if (wantName && (isName (t) || isPunct (t, "$")))
                        {
                            v.text += t.text;
                            wantName = false;
                        }
                        else if (isPunct (t, "::"))
                        {
                            v.text += t.text;
                            wantName = true;
                        }
                        else
                        {
                            break;
                        }
                        ++next;
                    }
                    if (wantName)
                    {
                        m_diags.error (m_t[next - 1]->pos, "expected a name after '::'");
                        return false;
                    }
                }
                else
                {
                    m_diags.error (first.pos, "unexpected '" + first.text + "' in the argument");
                    return false;
                }

                if (next < b)
                {
                    m_diags.error (m_t[next]->pos,
                                   "unexpected '" + m_t[next]->text + "' after the value");
                    return false;
                }
                return true;
            }

            std::vector<const Token*> m_t;
            Diagnostics& m_diags;
        };
    }

    std::size_t
    attributeGroupEnd (const std::vector<Token>& tokens, std::size_t i)
    {
        if (i + 1 >= tokens.size () || !isPunct (tokens[i], "[") || !isPunct (tokens[i + 1], "["))
        {
            return 0;
        }
        int depth = 0;
        for (std::size_t j = i; j < tokens.size (); ++j)
        {
            if (isOpen (tokens[j]))
            {
                ++depth;
            }
            else if (isClose (tokens[j]) && --depth == 0)
            {
                // the group must end with "]]"
                if (j > i + 1 && isPunct (tokens[j - 1], "]") && isPunct (tokens[j], "]"))
                {
                    return j + 1;
                }
                return 0;
            }
        }
        return 0;
    }

    std::vector<Tag>
    parseAttributeGroup (const std::vector<Token>& tokens, std::size_t begin, std::size_t end,
                         Diagnostics& diags)
    {
        return GroupParser (tokens, begin, end, diags).parse ();
    }
}
