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
#ifndef COOKCC_COOKCC_XML_HPP
#define COOKCC_COOKCC_XML_HPP

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace cookcc::xml
{
    /**
     * An element of a small XML reader, enough for XTX: elements, attributes, text, CDATA,
     * comments, processing instructions, a DOCTYPE without an internal subset, and the
     * predefined and numeric character references. The text is UTF-8.
     *
     * @author  Heng Yuan
     */
    struct Element
    {
        std::string name;
        std::vector<std::pair<std::string, std::string>> attributes;
        std::vector<Element> children;
        /** all the text directly inside the element, concatenated */
        std::string text;
        /** the line of the start tag, from 1 */
        unsigned line = 0;

        /**
         * Finds an attribute.
         *
         * @param   name
         *          the name of the attribute.
         * @return  its value, or null if there is none.
         */
        const std::string* attribute (std::string_view name) const;
    };

    /**
     * Reads a document.
     *
     * @param   text
     *          the document.
     * @param   root
     *          receives the root element.
     * @return  an empty string on success, otherwise the error, as "line N: message".
     */
    std::string parse (std::string_view text, Element& root);
}

#endif
