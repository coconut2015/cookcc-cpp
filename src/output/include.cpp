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
         * The lines that are preprocessor lines, skipping block comments. Each line is a
         * directive or not; a block comment that starts on a line hides the lines after it until
         * its end.
         */
        std::vector<bool>
        directiveLines (const std::vector<Line>& lines, std::vector<Directive>& directives)
        {
            std::vector<bool> is (lines.size (), false);
            directives.assign (lines.size (), {});
            bool inComment = false;
            for (std::size_t i = 0; i < lines.size (); ++i)
            {
                std::string_view text = lines[i].text;
                if (inComment)
                {
                    std::size_t end = text.find ("*/");
                    if (end == std::string_view::npos)
                    {
                        continue;
                    }
                    inComment = false;
                    text = text.substr (end + 2);
                }
                is[i] = directive (text, directives[i]);
                // a block comment that does not end on its line
                std::size_t open = text.rfind ("/*");
                if (open != std::string_view::npos &&
                    text.find ("*/", open + 2) == std::string_view::npos &&
                    text.substr (0, open).find ("//") == std::string_view::npos)
                {
                    inComment = true;
                }
            }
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
        std::vector<bool> is = directiveLines (lines, directives);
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
        std::vector<bool> is = directiveLines (lines, directives);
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
        }
        else
        {
            at = boundary;
            while (at > 0 && isCommentLine (lines[at - 1].text) && !is[at - 1])
            {
                --at;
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
