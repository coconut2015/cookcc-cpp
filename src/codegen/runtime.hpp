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

namespace cookcc::codegen
{
    /**
     * The members of the generated lexer that do not depend on the grammar, as C++ text that
     * goes inside the generated class template.
     */
    extern const char* const LEXER_RUNTIME;

    /** The same for the parser. */
    extern const char* const PARSER_RUNTIME;

    /**
     * The types of the parser that hold values, defined after the class template, since the
     * types of the values can be nested in the grammar class. BASE stands for its name.
     */
    extern const char* const PARSER_TYPES;
}
