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

// M0 spike 1: where tags can be written and what the token scan finds.

namespace calc
{

class [[cookcc::option(lexer_table = "ecs")]] Calc
{
public:
    enum class [[cookcc::tokens]] Token
    {
        A [[cookcc::group]], B,
        C [[cookcc::left]] = 5,
        D
    };

    [[cookcc::lex(R"([0-9]+)", token = A)]]
    int inlineMethod () { return 0; }

    [[cookcc::lex("x")]]
    void declaredOnly ();

    [[cookcc::lex("a")]] [[cookcc::lex("b")]]
    void repeated ();

    [[cookcc::lex("a"), cookcc::lex("b")]]
    void commaList ();

    [[using cookcc: lex("u")]]
    void usingPrefix ();

    [[nodiscard]] [[cookcc::rule(expr, "A")]]
    int withNodiscard ();

    [[nodiscard, cookcc::rule(expr, "B")]]
    int mixedGroup ();

    [[cookcc::lex("s")]]
    static void staticMethod ();

    [[cookcc::lex("v")]]
    virtual void virtualMethod ();

    [[cookcc::lex("c")]]
    // a comment
    /* another */
    void commentBetween ();

    /// doc comment
    [[cookcc::lex("d")]]
    void docCommentBefore ();

    template <class T>
    [[cookcc::rule(expr, "C")]]
    T templated (T t);

    void afterName [[cookcc::lex("n")]] ();

    [[cookcc::lex("y")]] int field;

    [[cookcc::lex("p")]]
    void prev1 (); void sameLine [[cookcc::lex("q")]] ();

    [[cookcc::lex("e")]] void prev2 (); [[cookcc::lex("f")]] void sameLine2 ();

private:
    [[cookcc::lex("z")]]
    void afterAccess ();
};

[[cookcc::lex("out")]]
void Calc::declaredOnly () {}

}   // namespace calc
