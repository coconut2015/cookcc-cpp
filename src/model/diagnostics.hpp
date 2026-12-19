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

#include <cstdio>
#include <string>
#include <vector>

namespace cookcc
{
    /**
     * A place in a source file. Lines and columns count from 1; 0 means unknown.
     *
     * @author  Heng Yuan
     */
    struct SourcePos
    {
        std::string file;
        unsigned line = 0;
        unsigned column = 0;
        /** byte offset in the file */
        unsigned offset = 0;

        /**
         * The position as compilers print it.
         *
         * @return  "file:line:column", or just the file when the line is unknown.
         */
        std::string str () const;

        /**
         * Whether two positions are the same.
         *
         * @param   other
         *          the other position.
         * @return  true if they are.
         */
        bool
        operator== (const SourcePos& other) const
        {
            return file == other.file && line == other.line && column == other.column;
        }
    };

    /**
     * How bad a diagnostic is.
     *
     * @author  Heng Yuan
     */
    enum class Severity
    {
        Error,
        Warning,
        Note
    };

    /**
     * A message about a place in a source file.
     *
     * @author  Heng Yuan
     */
    struct Diagnostic
    {
        Severity severity;
        SourcePos pos;
        std::string message;
    };

    /**
     * Collects the errors and warnings of a run, in the order they are found.
     *
     * @author  Heng Yuan
     */
    class Diagnostics
    {
    public:
        /**
         * Adds an error.
         *
         * @param   pos
         *          the place it is about.
         * @param   message
         *          the text.
         */
        void error (const SourcePos& pos, std::string message);
        /**
         * Adds a warning.
         *
         * @param   pos
         *          the place it is about.
         * @param   message
         *          the text.
         */
        void warning (const SourcePos& pos, std::string message);
        /**
         * Adds a note.
         *
         * @param   pos
         *          the place it is about.
         * @param   message
         *          the text.
         */
        void note (const SourcePos& pos, std::string message);

        /**
         * Whether there were errors.
         *
         * @return  true if there were.
         */
        bool
        hasErrors () const
        {
            return m_errors > 0;
        }

        /**
         * The number of errors.
         *
         * @return  the number.
         */
        unsigned
        errorCount () const
        {
            return m_errors;
        }

        /**
         * All diagnostics.
         *
         * @return  the diagnostics, in the order they were found unless sort () was called.
         */
        const std::vector<Diagnostic>&
        all () const
        {
            return m_diagnostics;
        }

        /**
         * Puts the diagnostics in source order: by file, line and column, those without a
         * position first. Diagnostics at the same place keep their order.
         */
        void sort ();

        /**
         * Prints each diagnostic as "file:line:column: error: message".
         *
         * @param   out
         *          where to print.
         */
        void print (std::FILE* out) const;

    private:
        std::vector<Diagnostic> m_diagnostics;
        unsigned m_errors = 0;
    };
}
