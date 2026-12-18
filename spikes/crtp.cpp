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

// M0 spike 2, follow-up: can a CRTP base name the derived class's nested types?
// Build with -DAT_CLASS_SCOPE to see the failure; without it, the type is named only in
// member function bodies, which are instantiated after the derived class is complete.

#include <variant>
#include <vector>

template <class Derived>
class Base
{
#ifdef AT_CLASS_SCOPE
    using value_type = std::variant<std::monostate, typename Derived::Inner>;
    std::vector<value_type> m_stack;
#endif

public:
    int
    yyParse ()
    {
        using value_type = std::variant<std::monostate, typename Derived::Inner>;
        std::vector<value_type> stack;
        stack.emplace_back (static_cast<Derived&> (*this).make ());
        return (int)stack.size ();
    }
};

class Grammar : public Base<Grammar>
{
public:
    struct Inner { int v; };
    Inner make () { return { 1 }; }
};

int
main ()
{
    Grammar g;
    return g.yyParse () == 1 ? 0 : 1;
}
