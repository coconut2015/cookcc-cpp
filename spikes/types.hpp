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

// M0 spike 2: method return and parameter types.

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace calc
{

struct Node {};
typedef std::unique_ptr<Node> NodePtr;
using Text = std::string;

class Types
{
public:
    struct Inner {};

    int i (int a);
    std::string s (const std::string& a, std::string_view v);
    Text t (Text a);
    NodePtr p (NodePtr&& a, std::unique_ptr<Node> b);
    Inner n (const Inner& a);
    std::vector<Inner> vec (std::vector<NodePtr> v);
    template <class T> T tp (T a);
    auto deduced () { return 1.5; }
    auto trailing () -> NodePtr;
    decltype (auto) dauto () { return 1; }
    Missing unknown (Missing a);
};

template <class V>
class TemplatedGrammar
{
public:
    V value (V a);
    std::vector<V> values (const V& a);
};

}   // namespace calc
