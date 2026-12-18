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
     */
    std::string baseMarker (const std::string& base);

    /**
     * The header to write before the first run: only the placeholder base class that the tool
     * parses the grammar class with (under __COOKCC__), and an #error for the compiler.
     */
    std::string writeStub (const std::string& base);

    /**
     * Writes the generated header: the placeholder for the tool's own parse, then the CRTP base
     * class with the lexer tables and driver.
     *
     * @param   source  the grammar header's name, for the comment at the top.
     * @return  the header, or an empty string if there were errors (in diags).
     */
    std::string writeHeader (const model::Grammar& g, const xtx::Document& xtx,
                             const xcc::XccDocument& xcc, const std::string& source,
                             Diagnostics& diags);
}
