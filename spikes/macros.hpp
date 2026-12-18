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

// M0 spike 3: tags written by macros.

#define LEX(p) [[cookcc::lex (p)]]
#define TAGS LEX ("a") LEX ("b")
#define NODISCARD [[nodiscard]]
#define EMPTY
#define COOKCC(...) [[clang::annotate ("cookcc:" #__VA_ARGS__)]]
#define PATTERN "[0-9]+"

class M
{
public:
    LEX ("x")
    void viaMacro ();

    TAGS
    void nested ();

    NODISCARD [[cookcc::lex ("y")]]
    int unrelatedMacro ();

    [[cookcc::lex ("z")]] EMPTY
    void emptyMacro ();

    [[cookcc::lex (PATTERN)]]
    void macroInsideTag ();

    COOKCC (lex (R"([0-9]+)", token = INTEGER))
    int annotated ();
};
