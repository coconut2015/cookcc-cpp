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
#include "model/diagnostics.hpp"

#include <algorithm>
#include <tuple>
#include <utility>

namespace cookcc
{
    std::string
    SourcePos::str () const
    {
        if (line == 0)
        {
            return file;
        }
        return file + ":" + std::to_string (line) + ":" + std::to_string (column);
    }

    void
    Diagnostics::error (const SourcePos& pos, std::string message)
    {
        m_diagnostics.push_back ({Severity::Error, pos, std::move (message)});
        ++m_errors;
    }

    void
    Diagnostics::warning (const SourcePos& pos, std::string message)
    {
        m_diagnostics.push_back ({Severity::Warning, pos, std::move (message)});
    }

    void
    Diagnostics::note (const SourcePos& pos, std::string message)
    {
        m_diagnostics.push_back ({Severity::Note, pos, std::move (message)});
    }

    void
    Diagnostics::sort ()
    {
        std::stable_sort (m_diagnostics.begin (), m_diagnostics.end (),
                          [] (const Diagnostic& a, const Diagnostic& b)
                          {
                              return std::tie (a.pos.file, a.pos.line, a.pos.column) <
                                     std::tie (b.pos.file, b.pos.line, b.pos.column);
                          });
    }

    void
    Diagnostics::print (std::FILE* out) const
    {
        for (const Diagnostic& d : m_diagnostics)
        {
            const char* severity = d.severity == Severity::Error     ? "error"
                                   : d.severity == Severity::Warning ? "warning"
                                                                     : "note";
            std::string pos = d.pos.str ();
            if (pos.empty ())
            {
                pos = "cookcc-cpp";
            }
            std::fprintf (out, "%s: %s: %s\n", pos.c_str (), severity, d.message.c_str ());
        }
    }
}
