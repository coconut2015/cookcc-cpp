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
// The values of the operators ( ), +, *, ? and | of the extended grammar, after the classes with
// the same names in CookCC's library cookcc-rt. The header that cookcc-cpp generates includes this
// file if the grammar uses them.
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
     * for a part of a rule, such as "@1", and they change when the grammar changes.
     */
    class AST
    {
    public:
        AST () = default;

        /**
         * @param   symbolName  it is not copied, such as a string literal.
         */
        AST (int symbol, const char* symbolName)
            : m_symbol (symbol)
            , m_symbolName (symbolName)
        {
        }

        int
        getSymbol () const
        {
            return m_symbol;
        }
        std::string_view
        getSymbolName () const
        {
            return m_symbolName;
        }

    private:
        int m_symbol = 0;
        const char* m_symbolName = "";
    };

    /**
     * The values of a group of symbols, such as (A B). A symbol without a value has an empty one.
     *
     * In a grammar class, the name ASTNode is this class with its YYValue.
     */
    template <class Value> class ASTNode : public AST
    {
    public:
        ASTNode () = default;
        ASTNode (int symbol, const char* symbolName, int rule)
            : AST (symbol, symbolName)
            , m_rule (rule)
        {
        }

        /** The production of the part that made the node, which tells alternatives apart. */
        int
        getRule () const
        {
            return m_rule;
        }

        std::size_t
        size () const
        {
            return m_children.size ();
        }
        bool
        empty () const
        {
            return m_children.empty ();
        }
        Value&
        operator[] (std::size_t i)
        {
            return m_children[i];
        }
        const Value&
        operator[] (std::size_t i) const
        {
            return m_children[i];
        }
        auto
        begin ()
        {
            return m_children.begin ();
        }
        auto
        begin () const
        {
            return m_children.begin ();
        }
        auto
        end ()
        {
            return m_children.end ();
        }
        auto
        end () const
        {
            return m_children.end ();
        }
        void
        add (Value&& value)
        {
            m_children.push_back (std::move (value));
        }

    private:
        int m_rule = 0;
        std::vector<Value> m_children;
    };

    /**
     * The values of a list, A* or A+. A list of groups, such as (A B)*, has all their values in one
     * node.
     */
    template <class Value> class ASTListNode : public ASTNode<Value>
    {
    public:
        using ASTNode<Value>::ASTNode;
    };
}

#endif // COOKCC_AST_HPP_INCLUDED
