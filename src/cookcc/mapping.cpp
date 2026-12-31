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
#include "cookcc/mapping.hpp"

#include "model/utf8.hpp"
#include "tags/tag.hpp"

#include <algorithm>
#include <map>
#include <set>

namespace cookcc::mapping
{
    namespace
    {
        using xcc::Origin;

        const Origin*
        findOrigin (const xcc::XccDocument& xcc, const std::string& id, unsigned line)
        {
            if (!id.empty ())
            {
                auto it = xcc.ids.find (id);
                if (it != xcc.ids.end ())
                {
                    return &it->second;
                }
            }
            if (line)
            {
                auto it = xcc.lines.find (line);
                if (it != xcc.lines.end ())
                {
                    return &it->second;
                }
            }
            return nullptr;
        }

        /**
         * An offset in the pattern as written to the .xcc, as an offset in its text. CookCC is a
         * Java program, so it counts UTF-16 code units: two for a character above U+FFFF.
         */
        std::size_t
        textOffset (const model::StringValue& pattern, long offset)
        {
            std::vector<std::size_t> toText;
            std::string written = xcc::patternForXcc (pattern.text, &toText);
            std::size_t at = 0;
            while (offset > 0 && at < written.size ())
            {
                unsigned long cp = 0;
                std::size_t length = decodeUtf8 (written, at, cp);
                at += std::max<std::size_t> (length, 1);
                offset -= length == 4 ? 2 : 1;
            }
            return toText[at];
        }

        SourcePos
        originPos (const Origin& o, const model::Grammar& g, long offset)
        {
            switch (o.kind)
            {
                case Origin::Kind::Lex:
                {
                    const model::Lex& lex = g.lexes[o.index];
                    if (offset < 0)
                    {
                        return lex.pos;
                    }
                    return tags::positionInString (lex.pattern, textOffset (lex.pattern, offset));
                }
                case Origin::Kind::Shortcut:
                {
                    const model::Shortcut& s = g.shortcuts[o.index];
                    if (offset < 0)
                    {
                        return s.pos;
                    }
                    return tags::positionInString (s.pattern, textOffset (s.pattern, offset));
                }
                case Origin::Kind::Rule:
                    return g.rules[o.index].pos;
                case Origin::Kind::Tokens:
                    return g.tokenGroups[o.index].pos.line ? g.tokenGroups[o.index].pos
                                                           : g.tokenEnumPos;
                case Origin::Kind::Ignore:
                    return g.ignores[o.index].pos;
            }
            return g.pos;
        }

        /**
         * "Error on line 10: pattern: ..." and "Error: ..." lose their prefix, since the message
         * is printed as an error anyway; "(line N)" becomes the C++ place.
         */
        std::string
        rewriteText (const std::string& text, const model::Grammar& g, const xcc::XccDocument& xcc)
        {
            std::string s = text;
            if (s.compare (0, 14, "Error on line ") == 0)
            {
                std::size_t colon = s.find (": ");
                if (colon != std::string::npos)
                {
                    s.erase (0, colon + 2);
                }
            }
            else if (s.compare (0, 7, "Error: ") == 0)
            {
                s.erase (0, 7);
            }
            std::string out;
            std::size_t i = 0;
            for (;;)
            {
                std::size_t at = s.find ("(line ", i);
                if (at == std::string::npos)
                {
                    out += s.substr (i);
                    break;
                }
                std::size_t end = s.find (')', at);
                unsigned line = 0;
                bool digits = end != std::string::npos && end > at + 6;
                for (std::size_t k = at + 6; digits && k < end; ++k)
                {
                    digits = s[k] >= '0' && s[k] <= '9';
                    line = line * 10 + (unsigned)(s[k] - '0');
                }
                const Origin* o = digits ? findOrigin (xcc, "", line) : nullptr;
                if (o)
                {
                    out += s.substr (i, at - i) + "(" + originPos (*o, g, -1).str () + ")";
                    i = end + 1;
                }
                else
                {
                    out += s.substr (i, at + 6 - i);
                    i = at + 6;
                }
            }
            while (!out.empty () && (out.back () == '\n' || out.back () == ' ' ||
                                     out.back () == '\t' || out.back () == '\r'))
            {
                out.pop_back ();
            }
            return out;
        }

        std::string
        describe (const Origin* o, const model::Grammar& g)
        {
            if (!o)
            {
                return "?";
            }
            switch (o->kind)
            {
                case Origin::Kind::Lex:
                {
                    const model::Lex& lex = g.lexes[o->index];
                    return "l" + std::to_string (lex.id) + " " + lex.pos.str () + " " +
                           g.methods[lex.method].name;
                }
                case Origin::Kind::Rule:
                {
                    const model::Rule& r = g.rules[o->index];
                    return "r" + std::to_string (r.id) + " " + r.pos.str () + " " +
                           g.methods[r.method].name;
                }
                case Origin::Kind::Shortcut:
                    return "shortcut " + g.shortcuts[o->index].name;
                case Origin::Kind::Tokens:
                    return "tokens " + g.tokenGroups[o->index].pos.str ();
                case Origin::Kind::Ignore:
                    return "ignore";
            }
            return "?";
        }

        std::string
        arrays (const std::vector<xtx::Array>& list, const char* indent)
        {
            std::string out;
            for (const xtx::Array& a : list)
            {
                out += std::string (indent) + "array " + a.name +
                       " size=" + std::to_string (a.values.size ()) +
                       " min=" + std::to_string (a.min) + " max=" + std::to_string (a.max);
                if (a.rows)
                {
                    out += " rows=" + std::to_string (a.rows) +
                           " columns=" + std::to_string (a.columns);
                }
                out += "\n";
            }
            return out;
        }

        std::string
        stats (const std::map<std::string, long>& s)
        {
            std::string out;
            for (const auto& kv : s)
            {
                out += " " + kv.first + "=" + std::to_string (kv.second);
            }
            return out;
        }

        const char*
        yes (bool b)
        {
            return b ? "true" : "false";
        }
    }

    void
    reportMessages (const xtx::Document& doc, const model::Grammar& g, const xcc::XccDocument& xcc,
                    Diagnostics& diags)
    {
        for (const xtx::Message& m : doc.messages)
        {
            const Origin* o = findOrigin (xcc, m.id, m.line);
            SourcePos pos = o ? originPos (*o, g, m.offset) : g.pos;
            std::string text = rewriteText (m.text, g, xcc);
            if (m.section == "internal")
            {
                text = "CookCC internal error: " + text;
            }
            if (m.error)
            {
                diags.error (pos, text);
            }
            else
            {
                diags.warning (pos, text);
            }
        }
    }

    bool
    checkIds (const xtx::Document& doc, const model::Grammar& g, const xcc::XccDocument& xcc,
              Diagnostics& diags)
    {
        bool ok = true;
        std::set<std::string> seen;
        auto check = [&] (const std::string& id, const char* what, Origin::Kind kind)
        {
            auto it = xcc.ids.find (id);
            if (it == xcc.ids.end () || it->second.kind != kind)
            {
                diags.error (g.pos, std::string ("the XTX has a ") + what + " with id '" + id +
                                        "', which cookcc-cpp did not write");
                ok = false;
            }
            seen.insert (id);
        };
        if (doc.lexer)
        {
            for (const xtx::Case& c : doc.lexer->cases)
            {
                if (c.internal.empty ())
                {
                    check (c.id, "lexer case", Origin::Kind::Lex);
                }
            }
        }
        if (doc.parser)
        {
            for (const xtx::Rule& r : doc.parser->rules)
            {
                // productions CookCC adds have no id; the start production has none either
                if (r.internal.empty () && !r.id.empty ())
                {
                    check (r.id, "production", Origin::Kind::Rule);
                }
            }
        }
        for (const model::Lex& lex : g.lexes)
        {
            if (!seen.count ("l" + std::to_string (lex.id)))
            {
                diags.error (lex.pos, "the XTX has no lexer case for this pattern");
                ok = false;
            }
        }
        for (const model::Rule& r : g.rules)
        {
            if (!seen.count ("r" + std::to_string (r.id)))
            {
                diags.error (r.pos, "the XTX has no production for this rule");
                ok = false;
            }
        }
        return ok;
    }

    std::string
    dump (const xtx::Document& doc, const model::Grammar& g, const xcc::XccDocument& xcc)
    {
        std::string out = "xtx version=" + std::to_string (doc.version) + "\n";
        for (const xtx::Token& t : doc.tokens)
        {
            out += "token " + t.name + "=" + std::to_string (t.value);
            if (!t.readable.empty ())
            {
                out += " readable=\"" + t.readable + "\"";
            }
            out += "\n";
        }
        if (doc.lexer)
        {
            const xtx::Lexer& l = *doc.lexer;
            out += "lexer table=" + l.table + " unicode=" + yes (l.unicode) +
                   (l.utf8 ? " utf8=true" : "") + " eob=" + yes (l.eob) +
                   " backup=" + yes (l.backup) + " bol=" + yes (l.bol) +
                   " bolstates=" + yes (l.bolStates) + " linemode=" + yes (l.lineMode) +
                   " yywrap=" + yes (l.yywrap) + " position=" + yes (l.position) + "\n";
            out += "  stats" + stats (l.stats) + "\n";
            for (const xtx::State& s : l.states)
            {
                out += "  state " + s.name + " begin=" + std::to_string (s.begin) + "\n";
            }
            for (const xtx::Case& c : l.cases)
            {
                out += "  case " + std::to_string (c.value) + " ";
                out += c.internal.empty () ? describe (findOrigin (xcc, c.id, 0), g)
                                           : "internal=" + c.internal;
                out += std::string (" newline=") + yes (c.newline);
                if (c.trail)
                {
                    out += std::string (" trail=") + (c.trail->fromEnd ? "end" : "start") + "," +
                           std::to_string (c.trail->length);
                }
                if (c.trailSplit)
                {
                    out += " trailsplit";
                }
                for (const xtx::Group& gr : c.groups)
                {
                    out += " group=" + gr.name;
                }
                out += "\n";
            }
            out += arrays (l.arrays, "  ");
        }
        if (doc.parser)
        {
            const xtx::Parser& p = *doc.parser;
            out += "parser table=" + p.table + " recovery=" + yes (p.recovery) +
                   " parseerror=" + yes (p.parseError) + " ignore=" + yes (p.ignore) +
                   " capture=" + yes (p.capture) + "\n";
            out += "  stats" + stats (p.stats) + "\n";
            std::map<long, std::string> names;
            for (const xtx::Symbol& s : p.symbols)
            {
                names[s.value] = s.name;
            }
            for (const xtx::Rule& r : p.rules)
            {
                out += "  rule " + std::to_string (r.value) + " ";
                out += r.internal.empty () ? describe (findOrigin (xcc, r.id, 0), g)
                                           : "internal=" + r.internal;
                out += ": " + r.lhs + " ->";
                for (long s : r.symbols)
                {
                    auto it = names.find (s);
                    if (it != names.end ())
                    {
                        out += " " + it->second;
                    }
                    else if (s > ' ' && s < 127 && s != '\'')
                    {
                        out += std::string (" '") + (char)s + "'";
                    }
                    else
                    {
                        out += " #" + std::to_string (s);
                    }
                }
                out += "\n";
            }
            out += arrays (p.arrays, "  ");
        }
        return out;
    }
}
