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
     */
    struct SourcePos
    {
        std::string file;
        unsigned line = 0;
        unsigned column = 0;
        /** byte offset in the file */
        unsigned offset = 0;

        /**
         * The position as compilers print it: "file:line:column", or just the file when the line
         * is unknown.
         */
        std::string str () const;

        bool
        operator== (const SourcePos& other) const
        {
            return file == other.file && line == other.line && column == other.column;
        }
    };

    enum class Severity
    {
        Error,
        Warning,
        Note
    };

    struct Diagnostic
    {
        Severity severity;
        SourcePos pos;
        std::string message;
    };

    /**
     * Collects the errors and warnings of a run, in the order they are found.
     */
    class Diagnostics
    {
    public:
        void error (const SourcePos& pos, std::string message);
        void warning (const SourcePos& pos, std::string message);
        void note (const SourcePos& pos, std::string message);

        bool
        hasErrors () const
        {
            return m_errors > 0;
        }

        unsigned
        errorCount () const
        {
            return m_errors;
        }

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
         */
        void print (std::FILE* out) const;

    private:
        std::vector<Diagnostic> m_diagnostics;
        unsigned m_errors = 0;
    };
}
