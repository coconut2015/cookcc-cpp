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
#include "xcc/writer.hpp"

#include "model/utf8.hpp"
#include "tags/tag.hpp"

#include <cstdio>
#include <vector>

namespace cookcc::xcc
{
    namespace
    {
        using model::Grammar;

        /**
         * Escapes text for XML element content or a double-quoted attribute value. Tab, new line
         * and carriage return are written as character references, so that XML readers keep them
         * as they are.
         */
        std::string
        escape (const std::string& s)
        {
            std::string out;
            for (char c : s)
            {
                switch (c)
                {
                    case '&':
                        out += "&amp;";
                        break;
                    case '<':
                        out += "&lt;";
                        break;
                    case '>':
                        out += "&gt;";
                        break;
                    case '"':
                        out += "&quot;";
                        break;
                    case '\t':
                        out += "&#9;";
                        break;
                    case '\n':
                        out += "&#10;";
                        break;
                    case '\r':
                        out += "&#13;";
                        break;
                    default:
                        out += c;
                }
            }
            return out;
        }

        std::string
        hex (unsigned char c)
        {
            char buf[8];
            std::snprintf (buf, sizeof (buf), "\\x%02X", c);
            return buf;
        }

        std::string
        pattern (const std::string& text)
        {
            return escape (patternForXcc (text, nullptr));
        }

        /**
         * An XML comment. "--" cannot appear in one, so it is written "- -". What XML cannot have
         * is written "?": control characters, and bytes that are not UTF-8, which a file name can
         * have.
         */
        std::string
        xmlComment (const std::string& s)
        {
            std::string text;
            for (std::size_t i = 0; i < s.size ();)
            {
                unsigned long cp = 0;
                const std::size_t length = decodeUtf8 (s, i, cp);
                const bool allowed = length != 0 && cp >= 0x20 && cp != 0xfffe && cp != 0xffff;
                text += allowed ? s.substr (i, length) : "?";
                i += length == 0 ? 1 : length;
            }
            for (std::size_t i = text.find ("--"); i != std::string::npos; i = text.find ("--", i))
            {
                text.replace (i, 2, "- -");
            }
            return "<!-- " + text + " -->";
        }

        class Writer
        {
        public:
            Writer (const Grammar& g, XccDocument& doc, Diagnostics& diags)
                : m_g (g)
                , m_doc (doc)
                , m_diags (diags)
            {
            }

            bool write ();

        private:
            void line (const std::string& s);
            void lineFrom (const std::string& s, Origin::Kind kind, std::size_t index);
            bool checkPattern (const model::StringValue& pattern);
            std::string comment (const SourcePos& pos, const std::string& what);

            void writeTokens ();
            void writeLexer ();
            void writeParser ();

            const Grammar& m_g;
            XccDocument& m_doc;
            Diagnostics& m_diags;
            unsigned m_line = 1;
        };

        void
        Writer::line (const std::string& s)
        {
            m_doc.text += s;
            m_doc.text += '\n';
            ++m_line;
        }

        void
        Writer::lineFrom (const std::string& s, Origin::Kind kind, std::size_t index)
        {
            m_doc.lines[m_line] = {kind, index};
            line (s);
        }

        std::string
        Writer::comment (const SourcePos& pos, const std::string& what)
        {
            return xmlComment (pos.str () + " " + what);
        }

        bool
        Writer::checkPattern (const model::StringValue& pattern)
        {
            for (std::size_t i = 0; i < pattern.text.size ();)
            {
                unsigned long cp = 0;
                std::size_t length = decodeUtf8 (pattern.text, i, cp);
                if (!m_g.options.utf8 && length != 1)
                {
                    m_diags.error (tags::positionInString (pattern, i),
                                   "characters outside ASCII in a pattern need the option "
                                   "utf8 = true; without it, match their UTF-8 bytes with pattern "
                                   "escapes such as \\xC3\\xA9");
                    return false;
                }
                if (length == 0)
                {
                    m_diags.error (tags::positionInString (pattern, i),
                                   "the pattern has a byte that is not part of a UTF-8 character; "
                                   "write the character itself or its code point, such as "
                                   "\\u00e9");
                    return false;
                }
                i += length;
            }
            return true;
        }

        void
        Writer::writeTokens ()
        {
            if (!m_g.tokenGroups.empty () &&
                m_g.tokenGroups.front ().assoc == model::Assoc::Nonassoc)
            {
                // CookCC gives a first group that is nonassoc no precedence, so another one goes
                // before it. It cannot be empty, but a character has no precedence anyway, and one
                // that no rule uses does not change the tables.
                line ("\t<tokens>'\\x05'</tokens>");
            }
            for (std::size_t i = 0; i < m_g.tokenGroups.size (); ++i)
            {
                const model::TokenGroup& group = m_g.tokenGroups[i];
                std::string names;
                for (const model::Token& t : group.tokens)
                {
                    names += (names.empty () ? "" : " ") + t.name;
                    if (!t.readable.empty ())
                    {
                        names += " \"";
                        for (char c : t.readable)
                        {
                            names += c == '"' || c == '\\' ? "\\" : "";
                            names += c;
                        }
                        names += "\"";
                    }
                }
                std::string type;
                switch (group.assoc)
                {
                    case model::Assoc::Left:
                        type = " type=\"left\"";
                        break;
                    case model::Assoc::Right:
                        type = " type=\"right\"";
                        break;
                    case model::Assoc::Nonassoc:
                        type = " type=\"nonassoc\"";
                        break;
                    case model::Assoc::None:
                    case model::Assoc::Group:
                        break;
                }
                std::string id = "t" + std::to_string (i);
                m_doc.ids[id] = {Origin::Kind::Tokens, i};
                lineFrom ("\t<tokens id=\"" + id + "\"" + type + ">" + escape (names) + "</tokens>",
                          Origin::Kind::Tokens, i);
            }
        }

        void
        Writer::writeLexer ()
        {
            const model::Options& o = m_g.options;
            line ("\t<lexer table=\"" + o.lexerTable + "\" linemode=\"" +
                  (o.lineMode ? "true" : "false") + "\" bol=\"" + (o.bol ? "true" : "false") +
                  "\" warnbackup=\"" + (o.warnBackup ? "true" : "false") + "\" yywrap=\"" +
                  (o.yywrap ? "true" : "false") + "\"" + (o.position ? " position=\"true\"" : "") +
                  ">");
            for (std::size_t i = 0; i < m_g.shortcuts.size (); ++i)
            {
                const model::Shortcut& s = m_g.shortcuts[i];
                std::string id = "s" + std::to_string (i);
                m_doc.ids[id] = {Origin::Kind::Shortcut, i};
                line ("\t\t" + comment (s.pos, "shortcut " + s.name));
                lineFrom ("\t\t<shortcut name=\"" + escape (s.name) + "\" id=\"" + id + "\">" +
                              pattern (s.pattern.text) + "</shortcut>",
                          Origin::Kind::Shortcut, i);
            }
            for (const model::Lex& lex : m_g.lexes)
            {
                std::string id = "l" + std::to_string (lex.id);
                m_doc.ids[id] = {Origin::Kind::Lex, lex.id};
                std::string indent = "\t\t";
                bool initialOnly = lex.states.size () == 1 && lex.states[0] == "INITIAL";
                line (indent + comment (lex.pos, m_g.methods[lex.method].name));
                if (!initialOnly)
                {
                    std::string states;
                    for (const std::string& s : lex.states)
                    {
                        states += (states.empty () ? "" : ",") + s;
                    }
                    line (indent + "<state name=\"" + escape (states) + "\">");
                    indent += '\t';
                }
                line (indent + "<rule id=\"" + id + "\">");
                lineFrom (indent + "\t<pattern" + (lex.nocase ? " nocase=\"true\"" : "") + ">" +
                              pattern (lex.pattern.text) + "</pattern>",
                          Origin::Kind::Lex, lex.id);
                line (indent + "</rule>");
                if (!initialOnly)
                {
                    line ("\t\t</state>");
                }
            }
            line ("\t</lexer>");
        }

        void
        Writer::writeParser ()
        {
            const model::Options& o = m_g.options;
            line ("\t<parser table=\"" + o.parserTable + "\"" +
                  (o.start.empty () ? "" : " start=\"" + escape (o.start) + "\"") +
                  (o.recovery ? "" : " recovery=\"false\"") + ">");

            // one <ignore>, first in the parser
            std::string list, capture;
            for (const model::Ignore& ig : m_g.ignores)
            {
                for (const std::string& s : ig.list)
                {
                    list += (list.empty () ? "" : " ") + s;
                }
                for (const std::string& s : ig.capture)
                {
                    capture += (capture.empty () ? "" : " ") + s;
                }
            }
            if (!m_g.ignores.empty ())
            {
                line ("\t\t" + comment (m_g.ignores[0].pos, "ignore"));
                lineFrom ("\t\t<ignore" + (list.empty () ? "" : " list=\"" + escape (list) + "\"") +
                              (capture.empty () ? "" : " capture=\"" + escape (capture) + "\"") +
                              "/>",
                          Origin::Kind::Ignore, 0);
            }

            // the rules grouped by their LHS, in the order each LHS first appears
            std::vector<std::string> order;
            for (const model::Rule& r : m_g.rules)
            {
                bool seen = false;
                for (const std::string& lhs : order)
                {
                    seen = seen || lhs == r.lhs;
                }
                if (!seen)
                {
                    order.push_back (r.lhs);
                }
            }
            for (const std::string& lhs : order)
            {
                line ("\t\t<grammar rule=\"" + escape (lhs) + "\">");
                for (const model::Rule& r : m_g.rules)
                {
                    if (r.lhs != lhs)
                    {
                        continue;
                    }
                    std::string id = "r" + std::to_string (r.id);
                    m_doc.ids[id] = {Origin::Kind::Rule, r.id};
                    line ("\t\t\t" + comment (r.pos, m_g.methods[r.method].name));
                    std::string prec;
                    if (r.precedence.kind != model::TokenRef::Kind::None)
                    {
                        prec = " precedence=\"" + escape (r.precedence.text) + "\"";
                    }
                    lineFrom ("\t\t\t<rhs id=\"" + id + "\"" + prec + ">" + escape (r.rhs.text) +
                                  "</rhs>",
                              Origin::Kind::Rule, r.id);
                }
                line ("\t\t</grammar>");
            }
            line ("\t</parser>");
        }

        bool
        Writer::write ()
        {
            bool ok = true;
            for (const model::Shortcut& s : m_g.shortcuts)
            {
                ok = checkPattern (s.pattern) && ok;
            }
            for (const model::Lex& lex : m_g.lexes)
            {
                ok = checkPattern (lex.pattern) && ok;
            }
            if (!ok)
            {
                return false;
            }

            line ("<?xml version=\"1.0\" encoding=\"UTF-8\"?>");
            line (xmlComment ("written by cookcc-cpp from " + m_g.pos.file + ", class " +
                              m_g.qualifiedName));
            line (m_g.options.utf8 ? "<cookcc utf8=\"true\">" : "<cookcc>");
            writeTokens ();
            if (!m_g.lexes.empty () || !m_g.shortcuts.empty ())
            {
                writeLexer ();
            }
            if (!m_g.rules.empty ())
            {
                writeParser ();
            }
            line ("</cookcc>");
            return true;
        }
    }

    std::string
    patternForXcc (const std::string& text, std::vector<std::size_t>* toText)
    {
        std::string out;
        if (toText)
        {
            toText->clear ();
        }
        for (std::size_t i = 0; i < text.size (); ++i)
        {
            unsigned char c = (unsigned char)text[i];
            std::string piece;
            std::size_t length = 1;
            if (c == '\t')
            {
                piece = "\\t";
            }
            else if (c == '\n')
            {
                piece = "\\n";
            }
            else if (c == '\r')
            {
                piece = "\\r";
            }
            else if (c < 0x20 || c == 0x7f)
            {
                piece = hex (c);
            }
            else if (text.compare (i, 3, "\xEF\xBF\xBE") == 0 ||
                     text.compare (i, 3, "\xEF\xBF\xBF") == 0)
            {
                // XML cannot have these two characters
                piece = text[i + 2] == '\xBE' ? "\\ufffe" : "\\uffff";
                length = 3;
            }
            else
            {
                piece = std::string (1, (char)c);
            }
            // After an odd number of backslashes such a character is escaped, which in a
            // pattern means the character itself: "\" and a tab is a tab. Its escape takes the
            // place of that backslash, which keeps its own offset.
            std::size_t backslashes = 0;
            while (backslashes < i && text[i - 1 - backslashes] == '\\')
            {
                ++backslashes;
            }
            bool escaped = piece.size () > 1 && backslashes % 2 == 1;
            if (escaped)
            {
                out.pop_back ();
                if (toText)
                {
                    toText->pop_back ();
                }
            }
            out += piece;
            if (toText)
            {
                toText->insert (toText->end (), piece.size (), i);
                if (escaped)
                {
                    (*toText)[toText->size () - piece.size ()] = i - 1;
                }
            }
            i += length - 1;
        }
        if (toText)
        {
            toText->push_back (text.size ());
        }
        return out;
    }

    bool
    writeXcc (const model::Grammar& g, XccDocument& doc, Diagnostics& diags)
    {
        doc = XccDocument ();
        return Writer (g, doc, diags).write ();
    }
}
