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
/**
 * @file
 * The values of the operators ( ), +, *, ? and | of the extended grammar, after the classes with
 * the same names in CookCC's library cookcc-rt. The header that cookcc-cpp generates includes this
 * file if the grammar uses them.
 */
#ifndef COOKCC_AST_HPP_INCLUDED
#define COOKCC_AST_HPP_INCLUDED

#include <cstddef>
#include <string_view>
#include <utility>
#include <vector>

namespace cookcc
{
    /**
     * What the nodes have in common: the number and the name of their symbol. CookCC makes these up
     * for a part of a rule, such as \@1, and they change when the grammar changes.
     *
     * @author  Heng Yuan
     */
    class AST
    {
    public:
        /** A node without a symbol. */
        AST () = default;

        /**
         * A node of a symbol.
         *
         * @param   symbol
         *          the number of the symbol.
         * @param   symbolName
         *          its name. It is not copied, so it has to outlive the node, as a string literal
         *          does.
         */
        AST (int symbol, const char* symbolName)
            : m_symbol (symbol)
            , m_symbolName (symbolName)
        {
        }

        /**
         * The number of the node's symbol.
         *
         * @return  the number.
         */
        int
        getSymbol () const
        {
            return m_symbol;
        }

        /**
         * The name of the node's symbol.
         *
         * @return  the name.
         */
        std::string_view
        getSymbolName () const
        {
            return m_symbolName;
        }

    private:
        /** The number of the symbol. */
        int m_symbol = 0;
        /** The name of the symbol. */
        const char* m_symbolName = "";
    };

    /**
     * The values of a group of symbols, such as (A B). A symbol without a value has an empty one.
     *
     * In a grammar class, the name ASTNode is this class with its YYValue.
     *
     * @tparam  Value
     *          the type of the values.
     * @author  Heng Yuan
     */
    template <class Value> class ASTNode : public AST
    {
    public:
        /** A node without values. */
        ASTNode () = default;

        /**
         * A node of a symbol, without values yet.
         *
         * @param   symbol
         *          the number of the symbol.
         * @param   symbolName
         *          its name. It is not copied, so it has to outlive the node, as a string literal
         *          does.
         * @param   rule
         *          the production that made the node.
         */
        ASTNode (int symbol, const char* symbolName, int rule)
            : AST (symbol, symbolName)
            , m_rule (rule)
        {
        }

        /**
         * The production that made the node, which tells alternatives apart.
         *
         * @return  the number of the production.
         */
        int
        getRule () const
        {
            return m_rule;
        }

        /**
         * The number of values.
         *
         * @return  the number.
         */
        std::size_t
        size () const
        {
            return m_children.size ();
        }

        /**
         * Whether the node has no values.
         *
         * @return  true if it has none.
         */
        bool
        empty () const
        {
            return m_children.empty ();
        }

        /**
         * A value.
         *
         * @param   i
         *          its place, from 0. It is not checked.
         * @return  the value.
         */
        Value&
        operator[] (std::size_t i)
        {
            return m_children[i];
        }

        /**
         * A value.
         *
         * @param   i
         *          its place, from 0. It is not checked.
         * @return  the value.
         */
        const Value&
        operator[] (std::size_t i) const
        {
            return m_children[i];
        }

        /**
         * The first value, for loops.
         *
         * @return  an iterator to it.
         */
        auto
        begin ()
        {
            return m_children.begin ();
        }

        /**
         * The first value, for loops.
         *
         * @return  an iterator to it.
         */
        auto
        begin () const
        {
            return m_children.begin ();
        }

        /**
         * The end of the values, for loops.
         *
         * @return  an iterator after the last value.
         */
        auto
        end ()
        {
            return m_children.end ();
        }

        /**
         * The end of the values, for loops.
         *
         * @return  an iterator after the last value.
         */
        auto
        end () const
        {
            return m_children.end ();
        }

        /**
         * Adds a value at the end.
         *
         * @param   value
         *          the value, which is moved.
         */
        void
        add (Value&& value)
        {
            m_children.push_back (std::move (value));
        }

    private:
        /** The production that made the node. */
        int m_rule = 0;
        /** The values. */
        std::vector<Value> m_children;
    };

    /**
     * The values of a list, A* or A+. A list of groups, such as (A B)*, has all their values in one
     * node.
     *
     * In a grammar class, the name ASTListNode is this class with its YYValue.
     *
     * @tparam  Value
     *          the type of the values.
     * @author  Heng Yuan
     */
    template <class Value> class ASTListNode : public ASTNode<Value>
    {
    public:
        /** The constructors of ASTNode. */
        using ASTNode<Value>::ASTNode;
    };
}

#endif // COOKCC_AST_HPP_INCLUDED
