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
#include "tags/args.hpp"

#include <algorithm>

namespace cookcc::tags
{
    std::string
    tagName (const Tag& tag)
    {
        return "cookcc::" + tag.name;
    }

    bool
    bindArguments (const Tag& tag, std::initializer_list<ArgSpec> specs, BoundArgs& out,
                   Diagnostics& diags)
    {
        bool ok = true;
        std::vector<ArgSpec> list (specs);
        if (list.empty ())
        {
            if (!tag.args.empty () || tag.hasParens)
            {
                diags.error (tag.pos, "'" + tagName (tag) + "' takes no arguments");
                return false;
            }
            return true;
        }

        std::size_t position = 0;
        bool named = false;
        for (const Argument& arg : tag.args)
        {
            std::string name = arg.name;
            if (name.empty ())
            {
                if (named)
                {
                    diags.error (arg.value.pos, "a positional argument cannot follow a named one");
                    ok = false;
                    continue;
                }
                if (position >= list.size ())
                {
                    diags.error (arg.value.pos, "too many arguments for '" + tagName (tag) + "'");
                    ok = false;
                    continue;
                }
                name = list[position++].name;
            }
            else
            {
                named = true;
                auto spec = std::find_if (list.begin (), list.end (),
                                          [&] (const ArgSpec& s) { return name == s.name; });
                if (spec == list.end ())
                {
                    std::string known;
                    for (const ArgSpec& s : list)
                    {
                        known += known.empty () ? "" : ", ";
                        known += s.name;
                    }
                    diags.error (arg.namePos, "unknown argument '" + name + "' for '" +
                                                  tagName (tag) + "'; it takes " + known);
                    ok = false;
                    continue;
                }
            }
            if (out.m_values.count (name))
            {
                diags.error (arg.name.empty () ? arg.value.pos : arg.namePos,
                             "argument '" + name + "' is given twice");
                ok = false;
                continue;
            }
            out.m_values[name] = &arg.value;
        }

        for (const ArgSpec& spec : list)
        {
            if (spec.required && !out.m_values.count (spec.name))
            {
                diags.error (tag.pos, "missing argument '" + std::string (spec.name) + "' for '" +
                                          tagName (tag) + "'");
                ok = false;
            }
        }
        return ok;
    }

    bool
    isIdentifier (const std::string& s)
    {
        if (s.empty () || (s[0] >= '0' && s[0] <= '9'))
        {
            return false;
        }
        for (char c : s)
        {
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                  c == '_'))
            {
                return false;
            }
        }
        return true;
    }

    void
    ValueReader::wrongKind (const Value& v, const std::string& arg, const char* expected)
    {
        std::string message = "'" + arg + "' must be " + expected;
        if (v.kind == Value::Kind::Identifier)
        {
            std::string macro = m_macroAt ? m_macroAt (v.pos.offset) : "";
            if (!macro.empty ())
            {
                message +=
                    "; '" + macro + "' is a macro, and cookcc-cpp does not expand macros in tags";
            }
        }
        m_diags.error (v.pos, message);
    }

    bool
    ValueReader::string (const Value& v, const std::string& arg, model::StringValue& out)
    {
        if (v.kind != Value::Kind::String)
        {
            wrongKind (v, arg, "a string literal");
            return false;
        }
        out.text = v.text;
        out.pos = v.pos;
        out.pieces = v.pieces;
        return true;
    }

    bool
    ValueReader::name (const Value& v, const std::string& arg, std::string& out)
    {
        if (v.kind != Value::Kind::Identifier && v.kind != Value::Kind::String)
        {
            wrongKind (v, arg, "a name");
            return false;
        }
        if (!isIdentifier (v.text))
        {
            m_diags.error (v.pos, "'" + arg + "' must be a name, not '" + v.text + "'");
            return false;
        }
        out = v.text;
        return true;
    }

    bool
    ValueReader::boolean (const Value& v, const std::string& arg, bool& out)
    {
        if (v.kind == Value::Kind::Identifier && (v.text == "true" || v.text == "false"))
        {
            out = v.text == "true";
            return true;
        }
        wrongKind (v, arg, "true or false");
        return false;
    }

    bool
    ValueReader::intList (const Value& v, const std::string& arg, std::vector<int>& out)
    {
        out.clear ();
        if (v.kind == Value::Kind::Integer)
        {
            out.push_back ((int)v.integer);
            return true;
        }
        if (v.kind != Value::Kind::List)
        {
            wrongKind (v, arg, "a number or a list of numbers such as (1, 3)");
            return false;
        }
        for (const Value& item : v.items)
        {
            if (item.kind != Value::Kind::Integer)
            {
                wrongKind (item, arg, "a list of numbers such as (1, 3)");
                return false;
            }
            out.push_back ((int)item.integer);
        }
        return true;
    }

    bool
    ValueReader::tokenRef (const Value& v, const std::string& arg, model::TokenRef& out)
    {
        out.pos = v.pos;
        if (v.kind == Value::Kind::Char)
        {
            out.kind = model::TokenRef::Kind::Char;
            out.text = v.text;
            return true;
        }
        if (v.kind != Value::Kind::Identifier || v.text == "true" || v.text == "false")
        {
            wrongKind (v, arg, "a token: a name, $, error or a character literal");
            return false;
        }
        if (v.text == "$")
        {
            out.kind = model::TokenRef::Kind::Eof;
            out.text = "$";
            return true;
        }
        if (v.text == "error")
        {
            out.kind = model::TokenRef::Kind::Error;
            out.text = "error";
            return true;
        }
        // Token::INTEGER names the enumerator INTEGER
        std::string::size_type colon = v.text.rfind ("::");
        out.kind = model::TokenRef::Kind::Name;
        out.text = colon == std::string::npos ? v.text : v.text.substr (colon + 2);
        return true;
    }

    bool
    ValueReader::words (const Value& v, const std::string& arg, std::vector<std::string>& out)
    {
        out.clear ();
        if (v.kind == Value::Kind::Identifier && isIdentifier (v.text))
        {
            out.push_back (v.text);
            return true;
        }
        if (v.kind != Value::Kind::String)
        {
            wrongKind (v, arg, "a string of names separated by spaces, or one name");
            return false;
        }
        std::string word;
        for (char c : v.text + " ")
        {
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == ',')
            {
                if (!word.empty ())
                {
                    if (!isIdentifier (word))
                    {
                        m_diags.error (v.pos,
                                       "'" + arg + "' has '" + word + "', which is not a name");
                        return false;
                    }
                    out.push_back (word);
                    word.clear ();
                }
            }
            else
            {
                word += c;
            }
        }
        return true;
    }

    namespace
    {
        bool
        isSpace (char c)
        {
            return c == ' ' || c == '\t' || c == '\n' || c == '\r';
        }

        bool
        isNameStart (char c)
        {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
        }

        /**
         * Counts the symbols of alternatives, as countRhsSymbols () does.
         *
         * @param   rhs
         *          the right hand side.
         * @param   pos
         *          where the alternatives start. It ends at the ')' after them, or at the end of
         *          the text.
         * @param   several
         *          set to whether there is more than one alternative.
         * @return  the number of symbols of the longest alternative, or -1 if the text cannot be
         *          split into symbols.
         */
        int
        countAlternatives (const std::string& rhs, std::size_t& pos, bool& several)
        {
            int best = 0;
            int count = 0;
            several = false;
            while (pos < rhs.size ())
            {
                char c = rhs[pos];
                if (c == ')')
                {
                    break;
                }
                if (isSpace (c) || c == '?' || c == '*' || c == '+')
                {
                    ++pos;
                    continue;
                }
                if (c == '|')
                {
                    best = std::max (best, count);
                    count = 0;
                    several = true;
                    ++pos;
                    continue;
                }
                if (c == '\'')
                {
                    // a character literal: 'x' or '\x'
                    std::size_t j = pos + 1;
                    if (j < rhs.size () && rhs[j] == '\\')
                    {
                        ++j;
                    }
                    ++j;
                    if (j >= rhs.size () || rhs[j] != '\'')
                    {
                        return -1;
                    }
                    ++count;
                    pos = j + 1;
                    continue;
                }
                if (c == '(')
                {
                    ++pos;
                    bool inner = false;
                    int symbols = countAlternatives (rhs, pos, inner);
                    if (symbols <= 0 || pos >= rhs.size ())
                    {
                        return -1;
                    }
                    ++pos;
                    std::size_t next = pos;
                    while (next < rhs.size () && isSpace (rhs[next]))
                    {
                        ++next;
                    }
                    bool hasOperator = next < rhs.size () &&
                                       (rhs[next] == '?' || rhs[next] == '*' || rhs[next] == '+');
                    // CookCC leaves out parentheses without an operator
                    count += hasOperator || inner ? 1 : symbols;
                    continue;
                }
                if (isNameStart (c))
                {
                    while (pos < rhs.size () &&
                           (isNameStart (rhs[pos]) || (rhs[pos] >= '0' && rhs[pos] <= '9')))
                    {
                        ++pos;
                    }
                    ++count;
                    continue;
                }
                return -1;
            }
            return std::max (best, count);
        }
    }

    int
    countRhsSymbols (const std::string& rhs)
    {
        std::size_t pos = 0;
        bool several = false;
        int symbols = countAlternatives (rhs, pos, several);
        return pos == rhs.size () ? symbols : -1;
    }
}
