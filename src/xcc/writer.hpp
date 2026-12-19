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
#ifndef COOKCC_XCC_WRITER_HPP
#define COOKCC_XCC_WRITER_HPP

#include "model/diagnostics.hpp"
#include "model/grammar.hpp"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace cookcc::xcc
{
    /**
     * What a part of the .xcc came from, so that CookCC's messages can be shown at the tag.
     *
     * @author  Heng Yuan
     */
    struct Origin
    {
        /**
         * The tag that a part came from.
         */
        enum class Kind
        {
            Lex,
            Rule,
            Shortcut,
            Tokens,
            Ignore
        };

        Kind kind = Kind::Lex;
        /** index in Grammar::lexes, rules, shortcuts, tokenGroups or ignores */
        std::size_t index = 0;
    };

    /**
     * A .xcc file, and what its parts came from.
     *
     * @author  Heng Yuan
     */
    struct XccDocument
    {
        std::string text;
        /** by the id written in the .xcc: l<n>, r<n>, s<n>, t<n> */
        std::map<std::string, Origin> ids;
        /** by the line (from 1) of each pattern, rhs, shortcut, tokens and ignore element */
        std::map<unsigned, Origin> lines;
    };

    /**
     * A pattern's text as written to the .xcc, before XML escaping: control characters become
     * pattern escapes (\\t, \\n, \\r, \\xHH), since CookCC does not take them as they are in a
     * character class. A control character after an odd number of backslashes is already escaped,
     * so that backslash becomes the escape's own.
     *
     * @param   text
     *          the pattern.
     * @param   toText
     *          if not null, receives for each character written the offset in text it came from,
     *          followed by the length of text.
     * @return  the escaped pattern.
     */
    std::string patternForXcc (const std::string& text, std::vector<std::size_t>* toText);

    /**
     * Writes the grammar as a CookCC .xcc document. Patterns with characters outside ASCII are
     * errors for now: a byte lexer would match the bytes of their UTF-8 forms one by one.
     *
     * @param   g
     *          the grammar.
     * @param   doc
     *          receives the document.
     * @param   diags
     *          receives the errors.
     * @return  false if there were errors.
     */
    bool writeXcc (const model::Grammar& g, XccDocument& doc, Diagnostics& diags);
}

#endif
