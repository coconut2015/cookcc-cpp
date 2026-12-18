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

#include "model/diagnostics.hpp"
#include "model/grammar.hpp"
#include "tags/tag.hpp"

#include <functional>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>

// Turning a tag's arguments into model values, with an error at the argument for anything wrong.
namespace cookcc::tags
{
    struct ArgSpec
    {
        const char* name;
        bool required;
    };

    /**
     * A tag's arguments by name, positional ones given the names of their positions.
     */
    class BoundArgs
    {
    public:
        const Value*
        get (const std::string& name) const
        {
            auto it = m_values.find (name);
            return it == m_values.end () ? nullptr : it->second;
        }

        std::map<std::string, const Value*> m_values;
    };

    /**
     * Matches a tag's arguments with the tag's parameters: positional arguments in order, then
     * named ones.
     *
     * @return  false if there was an error.
     */
    bool bindArguments (const Tag& tag, std::initializer_list<ArgSpec> specs, BoundArgs& out,
                        Diagnostics& diags);

    /**
     * The full name of a tag, for messages: "cookcc::lex".
     */
    std::string tagName (const Tag& tag);

    /**
     * Reads argument values. macroAt names the macro expanded at a file offset, if any, so that
     * a macro where a literal belongs gets a clear message.
     */
    class ValueReader
    {
    public:
        ValueReader (Diagnostics& diags, std::function<std::string (unsigned)> macroAt)
            : m_diags (diags)
            , m_macroAt (std::move (macroAt))
        {
        }

        /** a string literal */
        bool string (const Value& v, const std::string& arg, model::StringValue& out);
        /** a name, bare or in a string: lhs, start, a shortcut name */
        bool name (const Value& v, const std::string& arg, std::string& out);
        /** true or false */
        bool boolean (const Value& v, const std::string& arg, bool& out);
        /** a number or a list of numbers: args = 2, args = (1, 3) */
        bool intList (const Value& v, const std::string& arg, std::vector<int>& out);
        /** a token: a name (qualified or not), $, error or a character literal */
        bool tokenRef (const Value& v, const std::string& arg, model::TokenRef& out);
        /** names separated by spaces in a string, or one bare name: state, list, capture */
        bool words (const Value& v, const std::string& arg, std::vector<std::string>& out);

    private:
        void wrongKind (const Value& v, const std::string& arg, const char* expected);

        Diagnostics& m_diags;
        std::function<std::string (unsigned)> m_macroAt;
    };

    /**
     * Whether s is a C++ identifier (ASCII only).
     */
    bool isIdentifier (const std::string& s);

    /**
     * The number of symbols on the right hand side of a rule, as the args positions count them:
     * a group in parentheses counts as one, and with alternatives (|) the longest one counts.
     * Returns -1 if the text cannot be split into symbols.
     */
    int countRhsSymbols (const std::string& rhs);
}
