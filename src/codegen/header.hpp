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

#include <string>

namespace cookcc::codegen
{
    /**
     * The line in every generated header that names its base class, so that the tool can tell
     * whether a header it finds is one it wrote for the same name.
     *
     * @param   base
     *          the name of the base class.
     * @return  the line, without the line end.
     */
    std::string baseMarker (const std::string& base);

    /** The start of the line that names the grammar class a generated header was written for. */
    inline constexpr const char* CLASS_MARKER = "// cookcc-cpp class: ";
    /** The start of the line that names the file of that class, relative to the header. */
    inline constexpr const char* SOURCE_MARKER = "// cookcc-cpp source: ";

    /**
     * The stand-in for the generated header that the tool parses the grammar class with, given
     * to libclang in memory: only the placeholder base class (under __COOKCC__), and an #error
     * for a compiler.
     *
     * @param   base
     *          the name of the base class.
     * @return  the text of the header.
     */
    std::string writeStub (const std::string& base);

    /**
     * Writes the generated header: the placeholder for the tool's own parse, then the CRTP base
     * class with the lexer tables and driver.
     *
     * @param   g
     *          the grammar.
     * @param   xtx
     *          the tables that CookCC computed for it.
     * @param   xcc
     *          the input that CookCC computed them from.
     * @param   source
     *          the file of the grammar class, relative to the header.
     * @param   diags
     *          receives the errors.
     * @param   addedLine
     *          the line of the grammar file where the tool adds an #include of the header after
     *          writing it, from 1; 0 if none. The lines the header names count it.
     * @return  the header, or an empty string if there were errors.
     */
    std::string writeHeader (const model::Grammar& g, const xtx::Document& xtx,
                             const xcc::XccDocument& xcc, const std::string& source,
                             Diagnostics& diags, unsigned addedLine = 0);
}
