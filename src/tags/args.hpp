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
    /**
     * A parameter of a tag.
     *
     * @author  Heng Yuan
     */
    struct ArgSpec
    {
        const char* name;
        bool required;
    };

    /**
     * A tag's arguments by name, positional ones given the names of their positions.
     *
     * @author  Heng Yuan
     */
    class BoundArgs
    {
    public:
        /**
         * Finds an argument.
         *
         * @param   name
         *          the name of the argument.
         * @return  its value, or null if it was not given.
         */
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
     * @param   tag
     *          the tag.
     * @param   specs
     *          the tag's parameters, in order.
     * @param   out
     *          receives the arguments.
     * @param   diags
     *          receives the errors.
     * @return  false if there were errors.
     */
    bool bindArguments (const Tag& tag, std::initializer_list<ArgSpec> specs, BoundArgs& out,
                        Diagnostics& diags);

    /**
     * The full name of a tag, for messages.
     *
     * @param   tag
     *          the tag.
     * @return  the name, such as "cookcc::lex".
     */
    std::string tagName (const Tag& tag);

    /**
     * Reads argument values. macroAt names the macro expanded at a file offset, if any, so that
     * a macro where a literal belongs gets a clear message.
     *
     * @author  Heng Yuan
     */
    class ValueReader
    {
    public:
        /**
         * A reader for the arguments of one file.
         *
         * @param   diags
         *          receives the errors.
         * @param   macroAt
         *          the name of the macro expanded at a file offset, or an empty string.
         */
        ValueReader (Diagnostics& diags, std::function<std::string (unsigned)> macroAt)
            : m_diags (diags)
            , m_macroAt (std::move (macroAt))
        {
        }

        /**
         * Reads a string literal.
         *
         * @param   v
         *          the value.
         * @param   arg
         *          the name of the argument, for messages.
         * @param   out
         *          receives the string.
         * @return  false if there was an error.
         */
        bool string (const Value& v, const std::string& arg, model::StringValue& out);
        /**
         * Reads a name, bare or in a string: lhs, start, a shortcut name.
         *
         * @param   v
         *          the value.
         * @param   arg
         *          the name of the argument, for messages.
         * @param   out
         *          receives the name.
         * @return  false if there was an error.
         */
        bool name (const Value& v, const std::string& arg, std::string& out);
        /**
         * Reads true or false.
         *
         * @param   v
         *          the value.
         * @param   arg
         *          the name of the argument, for messages.
         * @param   out
         *          receives the value.
         * @return  false if there was an error.
         */
        bool boolean (const Value& v, const std::string& arg, bool& out);
        /**
         * Reads a number or a list of numbers: args = 2, args = (1, 3).
         *
         * @param   v
         *          the value.
         * @param   arg
         *          the name of the argument, for messages.
         * @param   out
         *          receives the numbers.
         * @return  false if there was an error.
         */
        bool intList (const Value& v, const std::string& arg, std::vector<int>& out);
        /**
         * Reads a token: a name (qualified or not), $, error or a character literal.
         *
         * @param   v
         *          the value.
         * @param   arg
         *          the name of the argument, for messages.
         * @param   out
         *          receives the token.
         * @return  false if there was an error.
         */
        bool tokenRef (const Value& v, const std::string& arg, model::TokenRef& out);
        /**
         * Reads names separated by spaces in a string, or one bare name: state, list, capture.
         *
         * @param   v
         *          the value.
         * @param   arg
         *          the name of the argument, for messages.
         * @param   out
         *          receives the names.
         * @return  false if there was an error.
         */
        bool words (const Value& v, const std::string& arg, std::vector<std::string>& out);

    private:
        /**
         * Reports a value of the wrong kind.
         *
         * @param   v
         *          the value.
         * @param   arg
         *          the name of the argument, for messages.
         * @param   expected
         *          what belongs there, for the message.
         */
        void wrongKind (const Value& v, const std::string& arg, const char* expected);

        Diagnostics& m_diags;
        std::function<std::string (unsigned)> m_macroAt;
    };

    /**
     * Whether a text is a C++ identifier (ASCII only).
     *
     * @param   s
     *          the text.
     * @return  true if it is.
     */
    bool isIdentifier (const std::string& s);

    /**
     * The number of symbols on the right hand side of a rule, as the args positions count them: a
     * group in parentheses with ?, * or + or with alternatives (|) counts as one, and with
     * alternatives the longest one counts. Parentheses without either group nothing, as in CookCC:
     * (A B) C has three symbols.
     *
     * @param   rhs
     *          the right hand side.
     * @return  the number, or -1 if the text cannot be split into symbols.
     */
    int countRhsSymbols (const std::string& rhs);
}
