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

#include "cookcc/xtx.hpp"
#include "model/diagnostics.hpp"
#include "model/grammar.hpp"
#include "xcc/writer.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace cookcc::codegen
{
    /**
     * The types of the values of tokens and nonterminals, which are the alternatives of the
     * generated YYValue, after std::monostate.
     */
    class ValueTypes
    {
    public:
        struct Alternative
        {
            /** the canonical type, or NODE or LIST */
            std::string key;
            /**
             * The type as C++ code inside a member of the generated class. It is taken from the
             * action with decltype: the header comes before the types of the grammar, so it
             * cannot name them.
             */
            std::string code;
        };

        /** the keys of ASTNode and ASTListNode, which are also their names in the generated class
         */
        static const char* const NODE;
        static const char* const LIST;

        /**
         * What the action of a rule that CookCC added for an operator makes: NODE, LIST, or null if
         * it passes on the value of its symbol, or has none.
         */
        static const char* made (const xtx::Rule& rule);

        /**
         * Finds the types, and checks that each parameter of a rule action takes the type that
         * its symbol has.
         *
         * @param   parser  null for a grammar without a parser.
         * @return  false if there were errors.
         */
        bool find (const model::Grammar& g, const xtx::Document& xtx, const xcc::XccDocument& xcc,
                   const xtx::Parser* parser, Diagnostics& diags);

        const std::vector<Alternative>&
        alternatives () const
        {
            return m_alternatives;
        }

        /** whether there are nodes or lists, so that the header needs cookcc/ast.hpp */
        bool
        hasNodes () const
        {
            return index (NODE) != 0 || index (LIST) != 0;
        }

        /** the index of the type in the variant; 0 if it is not in it */
        std::size_t index (const std::string& key) const;

        static std::string key (const model::Type& type);

    private:
        bool add (const std::string& key, const std::string& code);

        std::vector<Alternative> m_alternatives;
    };

    /** the model's rule of an XTX rule; null for one that CookCC added */
    const model::Rule* ruleOf (const model::Grammar& g, const xcc::XccDocument& xcc,
                               const xtx::Rule& rule);

    /** the value of a character literal such as '+' or '\n', or -1 */
    int charValue (const std::string& literal);
}
