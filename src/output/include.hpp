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

#include <string>
#include <vector>

/**
 * The #include of the generated header in the file of the grammar class. All of it works on the
 * text of the file, with no preprocessor: what the user wrote is what counts.
 */
namespace cookcc::output
{
    /** whether file names that differ only in case are the same file, as on Windows and macOS */
    extern const bool IGNORE_CASE;

    /**
     * Whether two file names are the same.
     *
     * @param   a
     *          a file name.
     * @param   b
     *          another file name.
     * @param   ignoreCase
     *          whether names that differ only in case are the same.
     * @return  true if they are.
     */
    bool sameName (const std::string& a, const std::string& b, bool ignoreCase = IGNORE_CASE);

    /**
     * An #include line.
     *
     * @author  Heng Yuan
     */
    struct Include
    {
        /** the path as written */
        std::string path;
        /** from 1 */
        unsigned line = 0;
    };

    /**
     * Finds the #include "..." and #include <...> lines whose last path component is fileName. The
     * ones inside #if count too.
     *
     * @param   text
     *          the text of the file.
     * @param   fileName
     *          the file name to look for, without directories.
     * @param   ignoreCase
     *          whether names that differ only in case are the same.
     * @return  the lines, in the order of the file.
     */
    std::vector<Include> findIncludes (const std::string& text, const std::string& fileName,
                                       bool ignoreCase = IGNORE_CASE);

    /**
     * The text with an #include added, and where.
     *
     * @author  Heng Yuan
     */
    struct AddedInclude
    {
        std::string text;
        /** the line of the #include, from 1 */
        unsigned line = 0;
    };

    /**
     * Adds #include "path" to the text: right after the last #include before the line of the
     * class, or right above that line (and the comments just above it) when that #include is in
     * #if, #ifdef or #ifndef, or there is none. A header guard does not count as #if. Keeps the
     * line endings (CRLF if the file has one) and a UTF-8 byte order mark.
     *
     * @param   text
     *          the text of the file.
     * @param   path
     *          the path to include.
     * @param   classLine
     *          the line where the declaration that holds the class starts: the class, or its
     *          outermost namespace or extern block. From 1.
     * @return  the new text, and the line of the #include.
     */
    AddedInclude addInclude (const std::string& text, const std::string& path, unsigned classLine);

    /**
     * The value of the line of a generated header that starts with a marker.
     *
     * @param   text
     *          the text of the header.
     * @param   marker
     *          the start of the line.
     * @return  the rest of the line, without the line end; empty if there is no such line.
     */
    std::string markerValue (const std::string& text, const std::string& marker);
}
