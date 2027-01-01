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
#include "cookcc/xtx.hpp"

#include "cookcc/xml.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdlib>

namespace cookcc::xtx
{
    namespace
    {
        using xml::Element;

        struct ReadError
        {
            std::string message;
        };

        [[noreturn]] void
        fail (const Element& e, const std::string& message)
        {
            throw ReadError{"line " + std::to_string (e.line) + ": <" + e.name + ">: " + message};
        }

        const std::string&
        required (const Element& e, const char* name)
        {
            const std::string* v = e.attribute (name);
            if (!v)
            {
                fail (e, std::string ("missing attribute ") + name);
            }
            return *v;
        }

        std::string
        optional (const Element& e, const char* name)
        {
            const std::string* v = e.attribute (name);
            return v ? *v : std::string ();
        }

        bool
        parseNumber (std::string_view s, long& out)
        {
            std::string str (s);
            if (str.empty () || !(str[0] == '-' || (str[0] >= '0' && str[0] <= '9')))
            {
                return false;
            }
            errno = 0;
            char* end = nullptr;
            long v = std::strtol (str.c_str (), &end, 10);
            if (errno != 0 || *end != '\0')
            {
                return false;
            }
            out = v;
            return true;
        }

        long
        number (const Element& e, const std::string& value, const char* name)
        {
            long v = 0;
            if (!parseNumber (value, v))
            {
                fail (e, std::string ("attribute ") + name + " is not a number: '" + value + "'");
            }
            return v;
        }

        long
        number (const Element& e, const char* name)
        {
            return number (e, required (e, name), name);
        }

        long
        optionalNumber (const Element& e, const char* name, long otherwise)
        {
            const std::string* v = e.attribute (name);
            return v ? number (e, *v, name) : otherwise;
        }

        bool
        boolean (const Element& e, const char* name)
        {
            const std::string& v = required (e, name);
            if (v != "true" && v != "false")
            {
                fail (e, std::string ("attribute ") + name + " is not true or false: '" + v + "'");
            }
            return v == "true";
        }

        bool
        fromEnd (const Element& e)
        {
            const std::string& v = required (e, "from");
            if (v != "start" && v != "end")
            {
                fail (e, "attribute from is not start or end: '" + v + "'");
            }
            return v == "end";
        }

        /** numbers separated by white space */
        std::vector<long>
        numbers (const Element& e, const std::string& text)
        {
            std::vector<long> out;
            std::size_t i = 0;
            while (i < text.size ())
            {
                std::size_t start = text.find_first_not_of (" \t\r\n", i);
                if (start == std::string::npos)
                {
                    break;
                }
                std::size_t end = text.find_first_of (" \t\r\n", start);
                if (end == std::string::npos)
                {
                    end = text.size ();
                }
                long v = 0;
                if (!parseNumber (std::string_view (text).substr (start, end - start), v))
                {
                    fail (e, "not a number: '" + text.substr (start, end - start) + "'");
                }
                out.push_back (v);
                i = end;
            }
            return out;
        }

        std::map<std::string, long>
        stats (const Element& e)
        {
            std::map<std::string, long> out;
            for (const auto& a : e.attributes)
            {
                out[a.first] = number (e, a.second, a.first.c_str ());
            }
            return out;
        }

        Array
        array (const Element& e)
        {
            Array a;
            a.name = required (e, "name");
            long size = number (e, "size");
            a.min = number (e, "min");
            a.max = number (e, "max");
            a.rows = optionalNumber (e, "rows", 0);
            a.columns = optionalNumber (e, "columns", 0);
            a.values = numbers (e, e.text);
            if ((long)a.values.size () != size)
            {
                fail (e, "array " + a.name + " has " + std::to_string (a.values.size ()) +
                             " values, not " + std::to_string (size));
            }
            if ((e.attribute ("rows") || e.attribute ("columns")) && a.rows * a.columns != size)
            {
                fail (e, "array " + a.name + " has " + std::to_string (size) + " values, not " +
                             std::to_string (a.rows) + " rows of " + std::to_string (a.columns));
            }
            for (long v : a.values)
            {
                if (v < a.min || v > a.max)
                {
                    fail (e, "array " + a.name + " has " + std::to_string (v) + ", outside " +
                                 std::to_string (a.min) + " to " + std::to_string (a.max));
                }
            }
            return a;
        }

        Position
        position (const Element& e)
        {
            Position p;
            p.offset = number (e, "offset");
            p.fromEnd = fromEnd (e);
            p.wholeChars = boolean (e, "wholechars");
            for (const Element& c : e.children)
            {
                if (c.name != "scan")
                {
                    fail (c, "unexpected in <" + e.name + ">");
                }
                Scan s;
                s.chars = numbers (c, required (c, "chars"));
                s.skip = number (c, "skip");
                s.wholeChars = boolean (c, "wholechars");
                if (s.chars.size () % 2 != 0)
                {
                    fail (c, "chars has an odd number of values");
                }
                p.scans.push_back (std::move (s));
            }
            return p;
        }

        const Element&
        child (const Element& e, const char* name)
        {
            for (const Element& c : e.children)
            {
                if (c.name == name)
                {
                    return c;
                }
            }
            fail (e, std::string ("missing <") + name + ">");
        }

        Case
        lexerCase (const Element& e)
        {
            Case c;
            c.value = number (e, "value");
            c.id = optional (e, "id");
            c.internal = optional (e, "internal");
            c.newline = boolean (e, "newline");
            for (const Element& k : e.children)
            {
                if (k.name == "trail")
                {
                    c.trail = Trail{fromEnd (k), number (k, "length"), boolean (k, "wholechars")};
                }
                else if (k.name == "trailsplit")
                {
                    c.trailSplit = TrailSplit{numbers (k, child (k, "head").text),
                                              numbers (k, child (k, "tail").text)};
                }
                else if (k.name == "group")
                {
                    c.groups.push_back (Group{required (k, "name"), position (child (k, "start")),
                                              position (child (k, "end"))});
                }
                else
                {
                    fail (k, "unexpected in <case>");
                }
            }
            return c;
        }

        Lexer
        lexer (const Element& e)
        {
            Lexer l;
            l.table = required (e, "table");
            l.unicode = boolean (e, "unicode");
            // only UTF-8 lexers have it
            l.utf8 = e.attribute ("utf8") && boolean (e, "utf8");
            l.eob = boolean (e, "eob");
            l.backup = boolean (e, "backup");
            l.bol = boolean (e, "bol");
            l.bolStates = boolean (e, "bolstates");
            l.lineMode = boolean (e, "linemode");
            l.yywrap = boolean (e, "yywrap");
            l.position = boolean (e, "position");
            for (const Element& c : e.children)
            {
                if (c.name == "stats")
                {
                    l.stats = stats (c);
                }
                else if (c.name == "state")
                {
                    l.states.push_back (State{required (c, "name"), number (c, "begin")});
                }
                else if (c.name == "case")
                {
                    l.cases.push_back (lexerCase (c));
                }
                else if (c.name == "array")
                {
                    l.arrays.push_back (array (c));
                }
                else
                {
                    fail (c, "unexpected in <lexer>");
                }
            }
            return l;
        }

        // Before cookcc PR 215, the compressed parser tables had a row of gotos for each state. Now
        // they have one for each nonterminal, and the XTX version is the same. The generated code
        // would read the old ones wrongly, so reject them. The values of gotodefault tell them
        // apart: they are states now, and were rows of gotos, whose numbers come after the states.
        // The sizes alone do not, since nonterminals that no rule uses can make them the same.
        void
        checkGotos (const Parser& p)
        {
            if (p.table != "compressed")
            {
                return;
            }
            const Array* base = p.array ("base");
            const Array* gotoDefault = p.array ("gotodefault");
            auto count = p.stats.find ("nonterminals");
            auto states = p.stats.find ("states");
            if (!base || !gotoDefault || count == p.stats.end () || states == p.stats.end () ||
                (long)gotoDefault->values.size () != count->second ||
                (long)base->values.size () != p.baseAdd + count->second ||
                std::any_of (gotoDefault->values.begin (), gotoDefault->values.end (),
                             [&] (long state) { return state < 0 || state >= states->second; }))
            {
                throw ReadError{
                    "the compressed parser tables are not in the format of CookCC 1.0.0; "
                    "use CookCC 1.0.0 or newer, or a new build of its master branch"};
            }
        }

        Parser
        parser (const Element& e)
        {
            Parser p;
            p.table = required (e, "table");
            p.recovery = boolean (e, "recovery");
            p.parseError = boolean (e, "parseerror");
            p.ignore = boolean (e, "ignore");
            p.capture = boolean (e, "capture");
            p.baseAdd = optionalNumber (e, "baseadd", -1);
            for (const Element& c : e.children)
            {
                if (c.name == "stats")
                {
                    p.stats = stats (c);
                }
                else if (c.name == "symbol")
                {
                    p.symbols.push_back (Symbol{number (c, "value"), required (c, "name")});
                }
                else if (c.name == "rule")
                {
                    Rule r;
                    r.value = number (c, "value");
                    r.id = optional (c, "id");
                    r.internal = optional (c, "internal");
                    r.lhs = required (c, "lhs");
                    r.symbol = number (c, "symbol");
                    long length = number (c, "length");
                    r.symbols = numbers (c, required (c, "symbols"));
                    r.terms = optional (c, "terms");
                    r.translated = optional (c, "translated");
                    if ((long)r.symbols.size () != length)
                    {
                        fail (c, "length is " + std::to_string (length) + " but symbols has " +
                                     std::to_string (r.symbols.size ()));
                    }
                    p.rules.push_back (std::move (r));
                }
                else if (c.name == "array")
                {
                    p.arrays.push_back (array (c));
                }
                else
                {
                    fail (c, "unexpected in <parser>");
                }
            }
            checkGotos (p);
            return p;
        }

        void
        document (const Element& root, Document& doc)
        {
            if (root.name != "xtx")
            {
                fail (root, "the document is not XTX");
            }
            doc.version = (int)number (root, "version");
            doc.generator = optional (root, "generator");
            if (doc.version > VERSION)
            {
                throw ReadError{"XTX version " + std::to_string (doc.version) +
                                " is newer than this cookcc-cpp reads (" +
                                std::to_string (VERSION) + "); use a newer cookcc-cpp"};
            }
            for (const Element& c : root.children)
            {
                if (c.name == "messages")
                {
                    for (const Element& m : c.children)
                    {
                        if (m.name != "error" && m.name != "warning")
                        {
                            fail (m, "unexpected in <messages>");
                        }
                        Message msg;
                        msg.error = m.name == "error";
                        msg.section = required (m, "section");
                        msg.type = required (m, "type");
                        msg.id = optional (m, "id");
                        msg.offset = optionalNumber (m, "offset", -1);
                        msg.line = (unsigned)optionalNumber (m, "line", 0);
                        msg.column = (unsigned)optionalNumber (m, "column", 0);
                        msg.text = m.text;
                        doc.messages.push_back (std::move (msg));
                    }
                }
                else if (c.name == "token")
                {
                    doc.tokens.push_back (Token{required (c, "name"), number (c, "value"),
                                                optional (c, "readable"), optional (c, "id")});
                }
                else if (c.name == "lexer")
                {
                    doc.lexer = lexer (c);
                }
                else if (c.name == "parser")
                {
                    doc.parser = parser (c);
                }
                else
                {
                    fail (c, "unexpected in <xtx>");
                }
            }
        }

        template <class T>
        const Array*
        findArray (const T& t, std::string_view name)
        {
            for (const Array& a : t.arrays)
            {
                if (a.name == name)
                {
                    return &a;
                }
            }
            return nullptr;
        }
    }

    const Array*
    Lexer::array (std::string_view name) const
    {
        return findArray (*this, name);
    }

    const Array*
    Parser::array (std::string_view name) const
    {
        return findArray (*this, name);
    }

    std::string
    read (std::string_view text, Document& doc)
    {
        doc = Document ();
        Element root;
        std::string error = xml::parse (text, root);
        if (!error.empty ())
        {
            return error;
        }
        try
        {
            document (root, doc);
        }
        catch (const ReadError& e)
        {
            return e.message;
        }
        return "";
    }
}
