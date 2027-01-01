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
#include "output/include.hpp"

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <vector>

namespace cookcc::output
{
    namespace
    {
        const std::string_view BOM = "\xEF\xBB\xBF";

        struct Line
        {
            /** where the line starts in the text */
            std::size_t start;
            /** where the next line starts: after the '\n', or the end of the text */
            std::size_t next;
            /** the line without its line end */
            std::string_view text;
        };

        std::vector<Line>
        splitLines (const std::string& text)
        {
            std::vector<Line> lines;
            std::size_t pos = text.compare (0, BOM.size (), BOM) == 0 ? BOM.size () : 0;
            while (pos < text.size ())
            {
                std::size_t nl = text.find ('\n', pos);
                std::size_t end = nl == std::string::npos ? text.size () : nl;
                std::size_t next = nl == std::string::npos ? text.size () : nl + 1;
                std::size_t textEnd = end > pos && text[end - 1] == '\r' ? end - 1 : end;
                lines.push_back ({pos, next, std::string_view (text).substr (pos, textEnd - pos)});
                pos = next;
            }
            return lines;
        }

        std::string_view
        trim (std::string_view s)
        {
            while (!s.empty () && (s.front () == ' ' || s.front () == '\t'))
            {
                s.remove_prefix (1);
            }
            while (!s.empty () && (s.back () == ' ' || s.back () == '\t'))
            {
                s.remove_suffix (1);
            }
            return s;
        }

        bool
        isWordChar (char c)
        {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                   c == '_';
        }

        /** A preprocessor line: "# word rest". */
        struct Directive
        {
            std::string_view word;
            std::string_view rest;
        };

        bool
        directive (std::string_view line, Directive& d)
        {
            line = trim (line);
            if (line.empty () || line.front () != '#')
            {
                return false;
            }
            line = trim (line.substr (1));
            std::size_t n = 0;
            while (n < line.size () && isWordChar (line[n]))
            {
                ++n;
            }
            d.word = line.substr (0, n);
            d.rest = trim (line.substr (n));
            return true;
        }

        /** The path of an #include line; empty if it is not one. */
        std::string_view
        includePath (const Directive& d)
        {
            if (d.word != "include" || d.rest.empty ())
            {
                return {};
            }
            char close = d.rest.front () == '"' ? '"' : d.rest.front () == '<' ? '>' : 0;
            std::size_t end = close ? d.rest.find (close, 1) : std::string_view::npos;
            return end == std::string_view::npos ? std::string_view () : d.rest.substr (1, end - 1);
        }

        std::string_view
        lastComponent (std::string_view path)
        {
            std::size_t slash = path.find_last_of ("/\\");
            return slash == std::string_view::npos ? path : path.substr (slash + 1);
        }

        /** The first word of a directive's argument, a macro name. */
        std::string_view
        firstWord (std::string_view s)
        {
            std::size_t n = 0;
            while (n < s.size () && isWordChar (s[n]))
            {
                ++n;
            }
            return s.substr (0, n);
        }

        /** Whether the line holds only a comment, or the end of a block comment. */
        bool
        isCommentLine (std::string_view line)
        {
            line = trim (line);
            return line.substr (0, 2) == "//" || line.substr (0, 2) == "/*" ||
                   line.substr (0, 1) == "*" ||
                   (line.size () >= 2 && line.substr (line.size () - 2) == "*/");
        }

        /**
         * Follows the comments and strings of a file from line to line.
         */
        class LineScanner
        {
        public:
            /**
             * Whether the next line goes on with something from the line before it: a comment, a
             * string, or a line that ends with a backslash.
             */
            bool
            inside () const
            {
                return m_state != State::Code || m_continued;
            }

            /**
             * Reads a line.
             *
             * @param   line
             *          the line without its line end.
             * @return  where the code starts: the first character after spaces and comments, or the
             *          length of the line if it has none or only goes on with code from the line
             *          before it. Only there can a preprocessor line start.
             */
            std::size_t
            next (std::string_view line)
            {
                m_hasCode = m_hasCode && inside ();
                m_continued = false;
                std::size_t i = m_state != State::Code ? skip (line, 0) : 0;
                std::size_t start = line.size ();
                while (i < line.size ())
                {
                    char c = line[i];
                    if (c == ' ' || c == '\t')
                    {
                        ++i;
                        continue;
                    }
                    if (c == '/' && line.substr (i, 2) == "/*")
                    {
                        m_state = State::Block;
                        i = skip (line, i + 2);
                        continue;
                    }
                    if (c == '/' && line.substr (i, 2) == "//")
                    {
                        m_state = State::LineComment;
                        i = skip (line, i);
                        continue;
                    }
                    if (c == '\\' && line.find_first_not_of (" \t", i + 1) == line.npos)
                    {
                        m_continued = true;
                        break;
                    }
                    if (!m_hasCode)
                    {
                        m_hasCode = true;
                        start = i;
                    }
                    if (c == '"' || c == '\'')
                    {
                        m_end = c;
                        m_state = State::Quoted;
                        i = skip (line, i + 1);
                    }
                    else if (isWordChar (c))
                    {
                        i = word (line, i);
                    }
                    else
                    {
                        ++i;
                    }
                }
                return start;
            }

        private:
            enum class State
            {
                Code,
                Block,
                /** a // comment */
                LineComment,
                /** a string or character literal */
                Quoted,
                Raw
            };

            /** Skips to the end of the comment or string, or of the line. */
            std::size_t
            skip (std::string_view line, std::size_t i)
            {
                if (m_state == State::Block || m_state == State::Raw)
                {
                    const std::string end = m_state == State::Block ? "*/" : m_end;
                    std::size_t found = line.find (end, i);
                    if (found == std::string_view::npos)
                    {
                        return line.size ();
                    }
                    m_state = State::Code;
                    return found + end.size ();
                }
                for (; m_state == State::Quoted && i < line.size (); ++i)
                {
                    if (line[i] == '\\')
                    {
                        ++i;
                    }
                    else if (line[i] == m_end[0])
                    {
                        m_state = State::Code;
                        return i + 1;
                    }
                }
                // only a backslash at the end of the line continues these, for GCC and Clang also
                // with spaces after it
                std::string_view text = trim (line);
                if (text.empty () || text.back () != '\\')
                {
                    m_state = State::Code;
                }
                return line.size ();
            }

            /** Skips a name, a number, or the start of a raw string. */
            std::size_t
            word (std::string_view line, std::size_t i)
            {
                const std::size_t start = i;
                const bool number = line[i] >= '0' && line[i] <= '9';
                while (i < line.size () &&
                       (isWordChar (line[i]) ||
                        (number && (line[i] == '.' || (line[i] == '\'' && i + 1 < line.size () &&
                                                       isWordChar (line[i + 1]))))))
                {
                    ++i;
                }
                std::string_view prefix = line.substr (start, i - start);
                if (i < line.size () && line[i] == '"' &&
                    (prefix == "R" || prefix == "u8R" || prefix == "uR" || prefix == "UR" ||
                     prefix == "LR"))
                {
                    std::size_t open = line.find ('(', i);
                    if (open != std::string_view::npos)
                    {
                        m_end = ")" + std::string (line.substr (i + 1, open - i - 1)) + "\"";
                        m_state = State::Raw;
                        i = skip (line, open + 1);
                    }
                }
                return i;
            }

            State m_state = State::Code;
            /** whether the last line ended with a backslash outside comments and strings */
            bool m_continued = false;
            /** whether there was code since the start of the line, or of the one that it continues
             */
            bool m_hasCode = false;
            /** what ends the string */
            std::string m_end;
        };

        /**
         * The lines that are preprocessor lines, outside comments and strings.
         *
         * @param   lines
         *          the lines of the file.
         * @param   directives
         *          receives the preprocessor line of each line that is one.
         * @param   inside
         *          receives for each line, and for the end of the file, whether it goes on
         *          with something from the line before it.
         * @return  for each line whether it is a preprocessor line.
         */
        std::vector<bool>
        directiveLines (const std::vector<Line>& lines, std::vector<Directive>& directives,
                        std::vector<bool>& inside)
        {
            std::vector<bool> is (lines.size (), false);
            directives.assign (lines.size (), {});
            inside.assign (lines.size () + 1, false);
            LineScanner scanner;
            for (std::size_t i = 0; i < lines.size (); ++i)
            {
                inside[i] = scanner.inside ();
                std::size_t start = scanner.next (lines[i].text);
                is[i] = directive (lines[i].text.substr (start), directives[i]);
            }
            inside[lines.size ()] = scanner.inside ();
            return is;
        }
    }

#if defined(_WIN32) || defined(__APPLE__)
    const bool IGNORE_CASE = true;
#else
    const bool IGNORE_CASE = false;
#endif

    bool
    sameName (const std::string& a, const std::string& b, bool ignoreCase)
    {
        if (!ignoreCase)
        {
            return a == b;
        }
        auto lower = [] (char c)
        {
            return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
        };
        return std::equal (a.begin (), a.end (), b.begin (), b.end (),
                           [&lower] (char x, char y) { return lower (x) == lower (y); });
    }

    std::vector<Include>
    findIncludes (const std::string& text, const std::string& fileName, bool ignoreCase)
    {
        std::vector<Include> found;
        std::vector<Line> lines = splitLines (text);
        std::vector<Directive> directives;
        std::vector<bool> inside;
        std::vector<bool> is = directiveLines (lines, directives, inside);
        for (std::size_t i = 0; i < lines.size (); ++i)
        {
            if (is[i] && sameName (std::string (lastComponent (includePath (directives[i]))),
                                   fileName, ignoreCase))
            {
                found.push_back ({std::string (includePath (directives[i])), (unsigned)i + 1});
            }
        }
        return found;
    }

    AddedInclude
    addInclude (const std::string& text, const std::string& path, unsigned classLine)
    {
        std::vector<Line> lines = splitLines (text);
        std::vector<Directive> directives;
        std::vector<bool> inside;
        std::vector<bool> is = directiveLines (lines, directives, inside);
        std::size_t boundary = classLine > 0 ? classLine - 1 : 0;
        if (boundary > lines.size ())
        {
            boundary = lines.size ();
        }

        // a header guard: #ifndef X, #define X first, and #endif last
        std::size_t guard = lines.size ();
        {
            std::vector<std::size_t> found;
            for (std::size_t i = 0; i < lines.size () && found.size () < 2; ++i)
            {
                if (is[i])
                {
                    found.push_back (i);
                }
            }
            std::size_t last = lines.size ();
            while (last > 0 && trim (lines[last - 1].text).empty ())
            {
                --last;
            }
            if (found.size () == 2 && directives[found[0]].word == "ifndef" &&
                directives[found[1]].word == "define" &&
                firstWord (directives[found[0]].rest) == firstWord (directives[found[1]].rest) &&
                !firstWord (directives[found[0]].rest).empty () && last > 0 && is[last - 1] &&
                directives[last - 1].word == "endif")
            {
                guard = found[0];
            }
        }

        // the last #include before the class, and whether it is in #if
        std::size_t lastInclude = lines.size ();
        bool conditional = false;
        int depth = 0;
        for (std::size_t i = 0; i < boundary; ++i)
        {
            if (!is[i])
            {
                continue;
            }
            std::string_view word = directives[i].word;
            if ((word == "if" || word == "ifdef" || word == "ifndef") && i != guard)
            {
                ++depth;
            }
            else if (word == "endif" && depth > 0)
            {
                --depth;
            }
            else if (!includePath (directives[i]).empty ())
            {
                lastInclude = i;
                conditional = depth > 0;
            }
        }

        std::size_t at; // the index of the line the #include is put before
        if (lastInclude < lines.size () && !conditional)
        {
            at = lastInclude + 1;
            while (at < boundary && inside[at])
            {
                // after a comment that starts on the line of the #include
                ++at;
            }
            if (inside[at])
            {
                // it ends on the line of the class: go before the #include, and before a comment
                // that ends there
                at = lastInclude;
                while (at > 0 && inside[at])
                {
                    --at;
                }
            }
        }
        else
        {
            at = boundary;
            while (at > 0 && (inside[at] || (isCommentLine (lines[at - 1].text) && !is[at - 1])))
            {
                --at;
            }
            if (at < boundary && !isCommentLine (lines[at].text))
            {
                // the comment starts after something else, such as #pragma once: go after it
                std::size_t after = at + 1;
                while (after < boundary && inside[after])
                {
                    ++after;
                }
                if (!inside[after])
                {
                    at = after;
                }
            }
        }

        std::string eol = text.find ("\r\n") != std::string::npos ? "\r\n" : "\n";
        std::string line = "#include \"" + path + "\"" + eol;
        AddedInclude result;
        result.line = (unsigned)at + 1;
        if (at < lines.size ())
        {
            result.text = text.substr (0, lines[at].start) + line + text.substr (lines[at].start);
        }
        else
        {
            result.text = text;
            if (!lines.empty () && lines.back ().next == text.size () && text.back () != '\n')
            {
                result.text += eol;
            }
            result.text += line;
        }
        return result;
    }

    std::string
    markerValue (const std::string& text, const std::string& marker)
    {
        for (const Line& line : splitLines (text))
        {
            if (line.text.substr (0, marker.size ()) == marker)
            {
                return std::string (line.text.substr (marker.size ()));
            }
        }
        return "";
    }
}
