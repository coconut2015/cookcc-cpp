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
#include <doctest.h>

#include <cookcc/ast.hpp>
#include <ostream>
#include <string>
#include <utility>

namespace
{
    using Node = cookcc::ASTNode<std::string>;

    /** Checks all numbers of a position. */
    void
    checkPosition (const cookcc::AST& node, std::string_view name, std::size_t line,
                   std::size_t column, std::size_t offset, std::size_t endLine,
                   std::size_t endColumn, std::size_t endOffset)
    {
        CHECK (node.getInputName () == name);
        CHECK (node.getLine () == line);
        CHECK (node.getColumn () == column);
        CHECK (node.getOffset () == offset);
        CHECK (node.getEndLine () == endLine);
        CHECK (node.getEndColumn () == endColumn);
        CHECK (node.getEndOffset () == endOffset);
    }
}

// ASTNodeTest.testPosition of cookcc-rt
TEST_CASE ("a node has no position until it is set")
{
    Node node (1, "expr", 0);
    checkPosition (node, "", 0, 0, 0, 0, 0, 0);
    node.setPosition ("test.txt", 2, 3, 10, 4, 5, 20);
    checkPosition (node, "test.txt", 2, 3, 10, 4, 5, 20);
    // the second one replaces all of the first one
    node.setPosition ("", 1, 2, 3, 6, 7, 8);
    checkPosition (node, "", 1, 2, 3, 6, 7, 8);
}

TEST_CASE ("a copy of a node keeps its position when the node changes")
{
    Node node (1, "expr", 0);
    node.setPosition ("a", 2, 3, 10, 4, 5, 20);
    const Node copy = node;
    node.setPosition ("b", 1, 1, 0, 1, 2, 1);
    checkPosition (copy, "a", 2, 3, 10, 4, 5, 20);
    checkPosition (node, "b", 1, 1, 0, 1, 2, 1);
    const Node moved = std::move (node);
    checkPosition (moved, "b", 1, 1, 0, 1, 2, 1);
}

TEST_CASE ("a class of one's own can have a position")
{
    struct Add : cookcc::AST
    {
        Add ()
            : AST (7, "add")
        {
        }
    };
    Add add;
    add.setPosition ("in", 1, 2, 1, 1, 5, 4);
    CHECK (add.getSymbol () == 7);
    checkPosition (add, "in", 1, 2, 1, 1, 5, 4);
}
