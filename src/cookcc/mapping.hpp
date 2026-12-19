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
#ifndef COOKCC_COOKCC_MAPPING_HPP
#define COOKCC_COOKCC_MAPPING_HPP

#include "cookcc/xtx.hpp"
#include "model/diagnostics.hpp"
#include "model/grammar.hpp"
#include "xcc/writer.hpp"

#include <string>

namespace cookcc::mapping
{
    /**
     * Reports CookCC's errors and warnings at the C++ tags they are about: by the id, else by the
     * line in the .xcc. An error in a pattern is shown at its character in the C++ string, and
     * "(line N)" references to the .xcc in the text become C++ positions.
     *
     * @param   doc
     *          the XTX that CookCC wrote.
     * @param   g
     *          the grammar.
     * @param   xcc
     *          the input that CookCC read.
     * @param   diags
     *          receives the messages.
     */
    void reportMessages (const xtx::Document& doc, const model::Grammar& g,
                         const xcc::XccDocument& xcc, Diagnostics& diags);

    /**
     * Checks that each case and production of the XTX belongs to a tag of the grammar, and that
     * each lex and rule tag has one. A mismatch is a bug in cookcc-cpp or CookCC.
     *
     * @param   doc
     *          the XTX that CookCC wrote.
     * @param   g
     *          the grammar.
     * @param   xcc
     *          the input that CookCC read.
     * @param   diags
     *          receives the errors.
     * @return  false if there were errors.
     */
    bool checkIds (const xtx::Document& doc, const model::Grammar& g, const xcc::XccDocument& xcc,
                   Diagnostics& diags);

    /**
     * The tables read from XTX, with each case and production matched to its tag, for tests and
     * debugging. Array values are left out; their names, sizes and ranges are shown.
     *
     * @param   doc
     *          the XTX that CookCC wrote.
     * @param   g
     *          the grammar.
     * @param   xcc
     *          the input that CookCC read.
     * @return  the text.
     */
    std::string dump (const xtx::Document& doc, const model::Grammar& g,
                      const xcc::XccDocument& xcc);
}

#endif
