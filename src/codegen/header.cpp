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
#include "codegen/header.hpp"

#include "codegen/templates.hpp"
#include "codegen/value_types.hpp"
#include "model/utf8.hpp"
#include "version.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <set>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace cookcc::codegen
{
    namespace
    {
        /**
         * The smallest integer type that holds the values of an array.
         */
        std::string
        elementType (long min, long max)
        {
            if (min >= 0)
            {
                if (max <= 0xff)
                {
                    return "std::uint8_t";
                }
                if (max <= 0xffff)
                {
                    return "std::uint16_t";
                }
                return "std::uint32_t";
            }
            if (min >= -0x80 && max <= 0x7f)
            {
                return "std::int8_t";
            }
            if (min >= -0x8000 && max <= 0x7fff)
            {
                return "std::int16_t";
            }
            return "std::int32_t";
        }

        /**
         * The items as the body of an array initializer, wrapped before column 100, without a
         * newline at the end.
         */
        std::string
        items (const std::vector<std::string>& v, const std::string& indent)
        {
            std::string r;
            std::string line = indent;
            for (std::size_t i = 0; i < v.size (); ++i)
            {
                std::string item = v[i] + (i + 1 < v.size () ? "," : "");
                if (line.size () + item.size () + 1 > 100 && line.size () > indent.size ())
                {
                    r += line + "\n";
                    line = indent;
                }
                if (line.size () > indent.size ())
                {
                    line += " ";
                }
                line += item;
            }
            return r + line;
        }

        std::string
        values (const std::vector<long>& v)
        {
            std::vector<std::string> text;
            text.reserve (v.size ());
            for (long value : v)
            {
                text.push_back (std::to_string (value));
            }
            return items (text, "        ");
        }

        /**
         * Text that is safe in a // comment: control characters as escapes.
         */
        std::string
        commentText (const std::string& text)
        {
            std::string r;
            for (char c : text)
            {
                unsigned char u = static_cast<unsigned char> (c);
                if (c == '\n')
                {
                    r += "\\n";
                }
                else if (c == '\t')
                {
                    r += "\\t";
                }
                else if (c == '\r')
                {
                    r += "\\r";
                }
                else if (u < 0x20 || u == 0x7f)
                {
                    static const char HEX[] = "0123456789abcdef";
                    r += "\\x";
                    r += HEX[u >> 4];
                    r += HEX[u & 15];
                }
                else
                {
                    r += c;
                }
            }
            // a backslash at the end of a // comment would continue it on the next line, for GCC
            // and Clang also with spaces after it
            std::size_t last = r.find_last_not_of (' ');
            if (last != std::string::npos && r[last] == '\\')
            {
                r += " (ends with a backslash)";
            }
            return r;
        }

        /**
         * A pattern for a comment. Compilers do not all read a header as UTF-8, so characters
         * outside ASCII are written as escapes.
         */
        std::string
        patternComment (const std::string& pattern)
        {
            std::string r;
            for (std::size_t i = 0; i < pattern.size ();)
            {
                unsigned long cp = 0;
                std::size_t length = decodeUtf8 (pattern, i, cp);
                if (length > 1)
                {
                    char buf[16];
                    std::snprintf (buf, sizeof (buf), "\\u{%lx}", cp);
                    r += buf;
                    i += length;
                }
                else
                {
                    r += pattern[i++];
                }
            }
            return commentText (r);
        }

        /** The code for a place in a token, some whole characters after another one. */
        std::string
        nextChars (const std::string& from, long count)
        {
            return "yyNextChars (" + from + ", " + std::to_string (count) + ", m_yyGroupLength)";
        }

        std::string
        tokenComment (const model::TokenRef& t)
        {
            switch (t.kind)
            {
                case model::TokenRef::Kind::Name:
                    return " // " + t.text;
                case model::TokenRef::Kind::Error:
                    return " // error";
                case model::TokenRef::Kind::Eof:
                    return " // $";
                default:
                    return "";
            }
        }

        /**
         * The value of a token that is a character literal. An escape can give a char above 127,
         * which is negative where char is signed, but CookCC numbers the characters from 0 to 255.
         */
        std::string
        charValue (const std::string& literal)
        {
            const bool numeric = literal.size () > 2 && literal[0] == '\'' && literal[1] == '\\' &&
                                 (literal[2] == 'x' || literal[2] == 'o' ||
                                  (literal[2] >= '0' && literal[2] <= '7'));
            return numeric ? "static_cast<unsigned char> (" + literal + ")" : literal;
        }

        std::string
        stringLiteral (const std::string& text)
        {
            std::string r = "\"";
            for (char c : text)
            {
                if (c == '"' || c == '\\')
                {
                    r += '\\';
                }
                r += c;
            }
            return r + "\"";
        }

        std::string
        guardName (const std::string& base)
        {
            std::string r = "COOKCC_GENERATED_";
            for (char c : base)
            {
                r += (c >= 'a' && c <= 'z') ? static_cast<char> (c - 'a' + 'A') : c;
            }
            return r + "_INCLUDED";
        }

        /** what the stub and the header have in common */
        json
        baseData (const std::string& base)
        {
            return {{"version", VERSION},
                    {"base", base},
                    {"baseMarker", baseMarker (base)},
                    {"guard", guardName (base)}};
        }

        long
        stat (const std::map<std::string, long>& stats, const char* name)
        {
            auto it = stats.find (name);
            return it == stats.end () ? 0 : it->second;
        }

        /**
         * A table.
         *
         * @param   doc
         *          its comment, if the template array_doc does not have one for the name.
         */
        json
        array (const std::string& name, const std::string& type, const std::vector<long>& v,
               const std::string& doc = "")
        {
            return {{"name", name},
                    {"type", type},
                    {"values", values (v)},
                    {"columns", 0},
                    {"doc", doc}};
        }

        json
        array (const xtx::Array& a, const std::string& prefix)
        {
            json r = array (prefix + a.name, elementType (a.min, a.max), a.values);
            r["columns"] = a.columns;
            return r;
        }

        /**
         * The columns of the tokens from the lexer. CookCC gives the values 1 to 4 to the error
         * token, the unknown tokens and those of the ignore and capture lists. A lexer that returns
         * each char can return them too, and then no rule uses them.
         *
         * @param   ecs
         *          the array "ecs" of the parser.
         * @return  the same with the column 2, of unknown tokens, for 1 to 4.
         */
        xtx::Array
        inputColumns (xtx::Array ecs)
        {
            for (std::size_t i = 1; i <= 4 && i < ecs.values.size (); ++i)
            {
                ecs.values[i] = 2;
            }
            return ecs;
        }

        /**
         * Finds the data of the templates: the text in the generated code that depends on the
         * grammar. The code itself is in the templates.
         */
        class HeaderWriter
        {
        public:
            HeaderWriter (const model::Grammar& g, const xtx::Document& xtx,
                          const xcc::XccDocument& xcc, Diagnostics& diags, unsigned addedLine)
                : m_g (g)
                , m_xtx (xtx)
                , m_xcc (xcc)
                , m_diags (diags)
                , m_addedLine (addedLine)
            {
            }

            std::string write (const std::string& source);

        private:
            bool checkStateNames (const std::string& header) const;
            json lexer (const xtx::Lexer& lexer);
            bool rows (const xtx::Lexer& lexer, json& data);
            json lexerCases (const xtx::Lexer& lexer);
            json lexerCase (const xtx::Lexer& lexer, const xtx::Case& c);
            static bool checksNewLine (const xtx::Lexer& lexer, const xtx::Case& c);
            bool sharesCode (const xtx::Case& c) const;
            void shareCode (json& data, const std::vector<const xtx::Case*>& same);
            json label (const xtx::Case& c, const model::Lex& lex) const;
            json groupCases (const xtx::Lexer& lexer);
            json tokens ();
            json valueTypes () const;
            json parser (const xtx::Parser& parser);
            json rules (const xtx::Parser& parser);
            json internalRule (const xtx::Rule& r) const;
            std::string argument (const model::Rule& rule, std::size_t param,
                                  const model::Type& type) const;
            unsigned shownLine (const SourcePos& pos) const;
            std::string position (const xtx::Position& p);
            std::string tokenValue (const model::TokenRef& t);
            const model::Lex* lexOf (const xtx::Case& c) const;

            const model::Grammar& m_g;
            const xtx::Document& m_xtx;
            const xcc::XccDocument& m_xcc;
            Diagnostics& m_diags;
            /** a line of the grammar file that an #include is added at, from 1; 0 if none */
            unsigned m_addedLine;
            /** what the number of a lexer state is multiplied by in the generated code */
            long m_row = 1;
            /** the tables after the runtime: group and trail data */
            json m_data = json::array ();
            ValueTypes m_values;
            unsigned m_scans = 0;
        };

        const model::Lex*
        HeaderWriter::lexOf (const xtx::Case& c) const
        {
            auto it = m_xcc.ids.find (c.id);
            if (it == m_xcc.ids.end () || it->second.kind != xcc::Origin::Kind::Lex ||
                it->second.index >= m_g.lexes.size ())
            {
                return nullptr;
            }
            return &m_g.lexes[it->second.index];
        }

        std::string
        HeaderWriter::tokenValue (const model::TokenRef& t)
        {
            switch (t.kind)
            {
                case model::TokenRef::Kind::Eof:
                    return "0";
                case model::TokenRef::Kind::Char:
                    return charValue (t.text);
                case model::TokenRef::Kind::Error:
                case model::TokenRef::Kind::Name:
                {
                    std::string name = t.kind == model::TokenRef::Kind::Error ? "error" : t.text;
                    for (const xtx::Token& token : m_xtx.tokens)
                    {
                        if (token.name == name)
                        {
                            return std::to_string (token.value);
                        }
                    }
                    if (t.kind == model::TokenRef::Kind::Error)
                    {
                        return "1";
                    }
                    m_diags.error (t.pos, "CookCC gave no value for the token '" + name + "'");
                    return "0";
                }
                case model::TokenRef::Kind::None:
                    break;
            }
            return "0";
        }

        /**
         * The names that the generated class declares. Its members are indented by four spaces, and
         * the code in them by more.
         *
         * @param   header
         *          the generated header.
         * @param   base
         *          the name of the class.
         * @return  each name as often as it is declared.
         */
        std::multiset<std::string>
        declaredNames (const std::string& header, const std::string& base)
        {
            std::multiset<std::string> names;
            // the definition after the placeholder
            std::size_t at = header.rfind ("\nclass " + base + "\n{\n");
            const std::size_t end = header.find ("\n};\n", at);
            while (at < end)
            {
                const std::size_t start = at + 1;
                at = header.find ('\n', start);
                std::string line = header.substr (start, at - start);
                if (line.size () < 5 || line.compare (0, 4, "    ") != 0 || line[4] == ' ' ||
                    line[4] == '/' || line[4] == '{' || line[4] == '}' ||
                    line.compare (4, 8, "template") == 0)
                {
                    continue;
                }
                // the name comes before the parameters, the size or the value
                std::size_t last = std::min ({line.find (" ("), line.find (" ="), line.find ('['),
                                              line.find (';'), line.find (" :"), line.size ()});
                std::size_t first = last;
                while (first > 0 &&
                       (std::isalnum ((unsigned char)line[first - 1]) || line[first - 1] == '_'))
                {
                    --first;
                }
                names.insert (line.substr (first, last - first));
            }
            return names;
        }

        /** A lexer state becomes a constant of the generated class, so it needs a name for one. */
        bool
        HeaderWriter::checkStateNames (const std::string& header) const
        {
            static const std::string KEYWORDS =
                " alignas alignof and and_eq asm auto bitand bitor bool break case catch "
                "char char16_t char32_t class compl const const_cast constexpr continue "
                "decltype default delete do double dynamic_cast else enum explicit export "
                "extern false float for friend goto if inline int long mutable namespace "
                "new noexcept not not_eq nullptr operator or or_eq private protected "
                "public register reinterpret_cast return short signed sizeof static "
                "static_assert static_cast struct switch template this thread_local throw "
                "true try typedef typeid typename union unsigned using virtual void "
                "volatile wchar_t while xor xor_eq ";
            const std::string& base = m_g.options.base;
            const std::multiset<std::string> declared = declaredNames (header, base);
            bool ok = true;
            std::set<std::string> reported;
            for (const model::Lex& lex : m_g.lexes)
            {
                for (const std::string& name : lex.states)
                {
                    const bool keyword = KEYWORDS.find (" " + name + " ") != std::string::npos;
                    // Derived is the parameter of the class template
                    if ((keyword || name == base || name == "Derived" ||
                         declared.count (name) > 1) &&
                        reported.insert (name).second)
                    {
                        m_diags.error (lex.pos, "the lexer state '" + name +
                                                    "' needs another name, since '" + name +
                                                    (keyword ? "' is a C++ keyword"
                                                             : "' is a name of the generated "
                                                               "class"));
                        ok = false;
                    }
                }
            }
            return ok;
        }

        std::string
        HeaderWriter::write (const std::string& source)
        {
            const std::string& base = m_g.options.base;
            const bool hasLexer = m_xtx.lexer.has_value ();
            const bool hasParser = m_xtx.parser.has_value ();
            if (!m_values.find (m_g, m_xtx, m_xcc, hasParser ? &*m_xtx.parser : nullptr, m_diags))
            {
                return "";
            }
            json data = baseData (base);
            data["sourceText"] = commentText (source);
            data["source"] = source;
            data["classMarker"] = CLASS_MARKER;
            data["sourceMarker"] = SOURCE_MARKER;
            data["class"] = m_g.qualifiedName;
            data["className"] = m_g.className;
            data["kind"] = !hasParser ? "lexer" : !hasLexer ? "parser" : "lexer and parser";
            data["hasLexer"] = hasLexer;
            data["hasParser"] = hasParser;
            data["hasNodes"] = m_values.hasNodes ();
            data["positions"] = hasLexer && hasParser && m_xtx.lexer->position;
            data["hasValue"] = hasParser || !m_values.alternatives ().empty ();
            data["hasTokenEnum"] = !m_g.tokenEnum.empty ();
            data["tokenEnum"] = m_g.tokenEnum;
            // the enum is a member of the grammar class
            std::size_t colons = m_g.tokenEnum.rfind ("::");
            data["tokenEnumName"] =
                colons == std::string::npos ? m_g.tokenEnum : m_g.tokenEnum.substr (colons + 2);
            data["tokens"] = tokens ();
            data["types"] = valueTypes ();
            std::string variant = "std::monostate";
            for (const json& type : data["types"])
            {
                variant += ", " + type["name"].get<std::string> ();
            }
            data["variant"] = variant;
            if (hasLexer)
            {
                data["lexer"] = lexer (*m_xtx.lexer);
            }
            if (hasParser)
            {
                data["parser"] = parser (*m_xtx.parser);
            }
            if (m_diags.hasErrors ())
            {
                return "";
            }
            std::string header = render ("header", data);
            return checkStateNames (header) ? header : std::string ();
        }

        json
        HeaderWriter::tokens ()
        {
            json r = json::array ();
            for (const model::TokenGroup& group : m_g.tokenGroups)
            {
                for (const model::Token& token : group.tokens)
                {
                    model::TokenRef ref;
                    ref.kind = model::TokenRef::Kind::Name;
                    ref.text = token.name;
                    ref.pos = token.pos;
                    r.push_back ({{"name", token.name}, {"value", tokenValue (ref)}});
                }
            }
            return r;
        }

        json
        HeaderWriter::valueTypes () const
        {
            json r = json::array ();
            for (const ValueTypes::Alternative& type : m_values.alternatives ())
            {
                r.push_back (
                    {{"name", "yyType" + std::to_string (r.size () + 1)}, {"code", type.code}});
            }
            return r;
        }

        json
        HeaderWriter::lexer (const xtx::Lexer& lexer)
        {
            if (lexer.unicode || lexer.eob)
            {
                m_diags.error (m_g.pos, "CookCC wrote a lexer with unicode or eob, which "
                                        "cookcc-cpp does not generate yet");
                return {};
            }
            if (const xtx::Array* next = lexer.array ("next"); next && lexer.table != "compressed")
            {
                // the accept value and the transitions
                m_row = next->columns + 1;
            }
            json data;
            data["table"] = lexer.table;
            data["states"] = json::array ();
            for (const xtx::State& s : lexer.states)
            {
                data["states"].push_back ({{"name", s.name}, {"value", s.begin * m_row}});
            }
            bool groups = false;
            bool trailSplits = false;
            for (const xtx::Case& c : lexer.cases)
            {
                groups = groups || !c.groups.empty ();
                trailSplits = trailSplits || c.trailSplit.has_value ();
            }
            data["backup"] = lexer.backup;
            data["bol"] = lexer.bol;
            data["bolStates"] = lexer.bolStates;
            data["lineMode"] = lexer.lineMode;
            data["yywrap"] = lexer.yywrap;
            data["wrapBOL"] = lexer.bol && lexer.yywrap;
            data["position"] = lexer.position;
            data["utf8"] = lexer.utf8;
            data["longTokens"] = m_g.options.longTokens;
            data["hasGroups"] = groups;
            data["trailSplits"] = trailSplits;
            data["eof"] = stat (lexer.stats, "eof");
            data["stateCount"] = stat (lexer.stats, "states");
            data["row"] = m_row;
            data["hasDefault"] = lexer.array ("default") != nullptr;
            data["hasMeta"] = lexer.array ("meta") != nullptr;
            data["columns"] = json::array ();
            data["arrays"] = json::array ();
            if (lexer.table == "compressed")
            {
                for (const xtx::Array& a : lexer.arrays)
                {
                    // the transitions on a \0 are only for the end-of-buffer marker
                    if (a.name != "nul")
                    {
                        data["arrays"].push_back (array (a, "yy_"));
                    }
                }
            }
            else if (!rows (lexer, data))
            {
                m_diags.error (m_g.pos, "CookCC wrote a lexer table '" + lexer.table +
                                            "' with missing parts");
            }
            data["cases"] = lexerCases (lexer);
            data["groupCases"] = groupCases (lexer);
            data["data"] = m_data;
            return data;
        }

        // the line once the #include is added, so that the next run writes the same
        unsigned
        HeaderWriter::shownLine (const SourcePos& pos) const
        {
            return pos.line + (m_addedLine > 0 && pos.line >= m_addedLine ? 1 : 0);
        }

        // The full and ecs tables as one array with a row for each state: its accept value, then
        // the state on each symbol. A state is the offset of its row, so that a transition is one
        // lookup without a multiplication, as in CookCC's Java lexers (cookcc PR 85).
        bool
        HeaderWriter::rows (const xtx::Lexer& lexer, json& data)
        {
            const xtx::Array* next = lexer.array ("next");
            const xtx::Array* accept = lexer.array ("accept");
            const xtx::Array* ecs = lexer.array ("ecs");
            if (!next || !accept || (lexer.table == "ecs" && !ecs) || next->columns <= 0 ||
                next->rows <= 0 || (long)next->values.size () != next->rows * next->columns ||
                (long)accept->values.size () < next->rows)
            {
                return false;
            }
            if (lexer.table == "ecs")
            {
                // column 0 is the accept value
                xtx::Array columns = *ecs;
                ++columns.min;
                ++columns.max;
                for (long& v : columns.values)
                {
                    ++v;
                }
                data["columns"].push_back (array (columns, "yy_"));
            }
            xtx::Array rows;
            rows.name = "next";
            rows.min = std::min (accept->min, 0L);
            rows.max = std::max (accept->max, (next->rows - 1) * m_row);
            rows.values.reserve ((std::size_t)(next->rows * m_row));
            for (long row = 0; row < next->rows; ++row)
            {
                rows.values.push_back (accept->values[(std::size_t)row]);
                for (long column = 0; column < next->columns; ++column)
                {
                    rows.values.push_back (
                        next->values[(std::size_t)(row * next->columns + column)] * m_row);
                }
            }
            data["arrays"].push_back (array (rows, "yy_"));
            return true;
        }

        json
        HeaderWriter::lexerCases (const xtx::Lexer& lexer)
        {
            // The rules whose code differs only in the token share it, which then comes from a
            // table. The processor cannot predict a jump to a case for each of many keywords.
            using Key = std::tuple<std::size_t, model::LexAction, bool, bool>;
            auto keyOf = [&] (const xtx::Case& c) -> Key
            {
                const model::Lex* lex = lexOf (c);
                return {lex->method, lex->action, checksNewLine (lexer, c),
                        lexer.position && c.newline};
            };
            std::map<Key, std::vector<const xtx::Case*>> same;
            for (const xtx::Case& c : lexer.cases)
            {
                if (sharesCode (c))
                {
                    same[keyOf (c)].push_back (&c);
                }
            }
            json r = json::array ();
            for (const xtx::Case& c : lexer.cases)
            {
                if (!sharesCode (c))
                {
                    r.push_back (lexerCase (lexer, c));
                    continue;
                }
                const std::vector<const xtx::Case*>& cases = same[keyOf (c)];
                if (cases[0] == &c)
                {
                    r.push_back (lexerCase (lexer, c));
                    shareCode (r.back (), cases);
                }
            }
            return r;
        }

        /**
         * Whether a case looks for a newline at the end of its token: if it can match one, or if
         * its text can be empty. The next token is not at the start of a line after any other.
         */
        bool
        HeaderWriter::checksNewLine (const xtx::Lexer& lexer, const xtx::Case& c)
        {
            return (lexer.bol || lexer.lineMode) &&
                   (c.newline || c.trail.has_value () || c.trailSplit.has_value ());
        }

        /**
         * Whether the code of a case depends on nothing but its method, its token and whether it
         * can match a newline.
         */
        bool
        HeaderWriter::sharesCode (const xtx::Case& c) const
        {
            return c.internal.empty () && lexOf (c) && !c.trail && !c.trailSplit &&
                   c.groups.empty ();
        }

        /**
         * Gives the code of a case to all cases with the same code but for the token.
         *
         * @param   data
         *          the data of the first case.
         * @param   same
         *          the cases, with the first one.
         */
        void
        HeaderWriter::shareCode (json& data, const std::vector<const xtx::Case*>& same)
        {
            std::vector<std::string> tokens = {data["token"].get<std::string> ()};
            long first = same[0]->value;
            long last = first;
            data["labels"] = json::array ();
            for (const xtx::Case* c : same)
            {
                const model::Lex* lex = lexOf (*c);
                data["labels"].push_back (label (*c, *lex));
                if (c != same[0])
                {
                    tokens.push_back (tokenValue (lex->token));
                }
                first = std::min (first, c->value);
                last = std::max (last, c->value);
            }
            if (std::count (tokens.begin (), tokens.end (), tokens[0]) == (long)tokens.size ())
            {
                return;
            }
            // the numbers of the cases can have gaps
            std::vector<std::string> table ((std::size_t)(last - first + 1), "0");
            for (std::size_t i = 0; i < same.size (); ++i)
            {
                table[(std::size_t)(same[i]->value - first)] = tokens[i];
            }
            // the table does not say which token is whose; they differ, so each rule names one
            for (std::size_t i = 0; i < same.size (); ++i)
            {
                json& text = data["labels"][i]["text"];
                text =
                    text.get<std::string> () + " -> " + commentText (lexOf (*same[i])->token.text);
            }
            data["tokens"] = items (table, "                        ");
            data["firstCase"] = first;
        }

        /**
         * The number of a case, and what it is for.
         */
        json
        HeaderWriter::label (const xtx::Case& c, const model::Lex& lex) const
        {
            return {{"value", c.value},
                    {"text", m_g.methods[lex.method].name + ", line " +
                                 std::to_string (shownLine (lex.pos)) + ": " +
                                 patternComment (lex.pattern.text)}};
        }

        json
        HeaderWriter::lexerCase (const xtx::Lexer& lexer, const xtx::Case& c)
        {
            json data;
            data["value"] = c.value;
            data["checkNewLine"] = checksNewLine (lexer, c);
            data["newLine"] = lexer.position && c.newline;
            if (!c.internal.empty ())
            {
                data["labels"] = json::array ();
                data["labels"].push_back ({{"value", c.value}, {"text", c.internal}});
                data["action"] = c.internal == "eof" ? "eof" : "echo";
                return data;
            }
            const model::Lex* lex = lexOf (c);
            if (!lex)
            {
                m_diags.error (m_g.pos, "CookCC's case " + std::to_string (c.value) +
                                            " has the id '" + c.id + "', which names no lex tag");
                return data;
            }
            const model::Method& method = m_g.methods[lex->method];
            data["labels"] = json::array ();
            data["labels"].push_back (label (c, *lex));
            data["token"] = tokenValue (lex->token);
            data["tokenComment"] = tokenComment (lex->token);
            data["tokens"] = "";
            data["trail"] = "";
            if (c.trail)
            {
                data["trail"] = c.trail->fromEnd ? "end" : "start";
                data["trailWholeChars"] = c.trail->wholeChars;
                data["trailLength"] = c.trail->length;
            }
            else if (c.trailSplit)
            {
                data["trail"] = "split";
                std::string name = "yy_trail" + std::to_string (c.value);
                m_data.push_back (array (name + "Head", "unsigned short", c.trailSplit->head,
                                         "The DFA for the text of case " +
                                             std::to_string (c.value) + ", for yyTrailSplit ()."));
                m_data.push_back (array (name + "Tail", "unsigned short", c.trailSplit->tail,
                                         "The DFA for the trailing context of case " +
                                             std::to_string (c.value) + ", for yyTrailSplit ()."));
            }
            data["hasGroups"] = !c.groups.empty ();
            data["method"] = method.name;
            switch (lex->action)
            {
                case model::LexAction::Continue:
                    data["action"] = "continue";
                    break;
                case model::LexAction::ReturnToken:
                    data["action"] = method.result.kind == model::Type::Kind::TokenEnum
                                         ? "returnEnum"
                                         : "returnInt";
                    break;
                case model::LexAction::Token:
                    data["action"] = "token";
                    break;
                case model::LexAction::TokenWithValue:
                    data["action"] = "value";
                    data["type"] = m_values.index (ValueTypes::key (method.result));
                    break;
            }
            return data;
        }

        json
        HeaderWriter::parser (const xtx::Parser& parser)
        {
            json data;
            data["table"] = parser.table;
            data["recovery"] = parser.recovery;
            data["ignore"] = parser.ignore;
            data["capture"] = parser.capture;
            data["maxTerminal"] = stat (parser.stats, "maxterminal");
            data["stateCount"] = stat (parser.stats, "states");
            data["usedTerminals"] = stat (parser.stats, "usedterminals");
            data["baseAdd"] = parser.baseAdd;
            data["hasDefault"] = parser.array ("default") != nullptr;
            data["hasMeta"] = parser.array ("meta") != nullptr;
            data["arrays"] = json::array ();
            for (const xtx::Array& a : parser.arrays)
            {
                if (a.name == "ecs")
                {
                    data["arrays"].push_back (array (inputColumns (a), "yy_parser_"));
                }
                else if (a.name != "reverse")
                {
                    data["arrays"].push_back (array (a, "yy_parser_"));
                }
            }

            std::vector<std::string> names;
            for (const xtx::Symbol& s : parser.symbols)
            {
                if (s.value >= 256)
                {
                    std::size_t i = (std::size_t)s.value - 256;
                    if (names.size () <= i)
                    {
                        names.resize (i + 1);
                    }
                    names[i] = s.name;
                }
            }
            data["symbolNames"] = json::array ();
            for (const std::string& name : names)
            {
                data["symbolNames"].push_back (stringLiteral (name));
            }
            data["readableNames"] = json::array ();
            for (const xtx::Token& t : m_xtx.tokens)
            {
                if (!t.readable.empty ())
                {
                    data["readableNames"].push_back (
                        {{"value", t.value}, {"name", stringLiteral (t.readable)}});
                }
            }
            data["rules"] = rules (parser);
            // where an int is in YYValue, if any action returns one; 0 is no value
            data["intValue"] = m_values.index ("int");
            return data;
        }

        json
        HeaderWriter::rules (const xtx::Parser& parser)
        {
            json data = json::array ();
            for (const xtx::Rule& r : parser.rules)
            {
                const model::Rule* rule = ruleOf (m_g, m_xcc, r);
                if (!rule)
                {
                    if (r.internal.empty ())
                    {
                        m_diags.error (m_g.pos, "CookCC's rule " + std::to_string (r.value) +
                                                    " has the id '" + r.id +
                                                    "', which names no rule tag");
                        return data;
                    }
                    data.push_back (internalRule (r));
                    continue;
                }

                const model::Method& method = m_g.methods[rule->method];
                std::string call = "self ()." + method.name + " (";
                for (std::size_t i = 0; i < rule->args.size (); ++i)
                {
                    call += (i == 0 ? "" : ", ") + argument (*rule, i, method.params[i].type);
                }
                json entry;
                entry["value"] = r.value;
                entry["text"] = method.name + ", line " + std::to_string (shownLine (rule->pos)) +
                                ": " + commentText (rule->lhs + " : " + rule->rhs.text);
                entry["call"] = call + ")";
                switch (rule->action)
                {
                    case model::RuleAction::NoValue:
                        entry["action"] = "call";
                        break;
                    case model::RuleAction::EndParse:
                        entry["action"] = "endParse";
                        break;
                    case model::RuleAction::Value:
                        entry["action"] = "value";
                        entry["type"] = m_values.index (ValueTypes::key (method.result));
                        break;
                }
                data.push_back (entry);
            }
            return data;
        }

        /**
         * A production that CookCC added for the operators ?, *, +, | and ( ), with the values
         * that its Java template gives them.
         */
        json
        HeaderWriter::internalRule (const xtx::Rule& r) const
        {
            json data;
            data["value"] = r.value;
            data["text"] = commentText (r.lhs + " : " + r.terms);
            const char* key = ValueTypes::made (r);
            if (!key)
            {
                data["action"] = r.symbols.empty () ? "none" : "copy";
                return data;
            }
            bool append =
                key == ValueTypes::LIST && !r.symbols.empty () && r.symbols[0] == r.symbol;
            data["action"] = append ? "appendNode" : "makeNode";
            data["node"] = key;
            data["type"] = m_values.index (key);
            data["size"] = r.symbols.size ();
            data["symbol"] = r.symbol;
            data["name"] = stringLiteral (r.lhs);
            return data;
        }

        /** The value that a rule's action gets for a parameter: moved out of the stack. */
        std::string
        HeaderWriter::argument (const model::Rule& rule, std::size_t param,
                                const model::Type& type) const
        {
            const std::string arg = std::to_string (rule.args[param]);
            std::string value;
            if (type.kind == model::Type::Kind::AnyValue)
            {
                value = "yyArgValue (" + arg + ")";
            }
            else
            {
                std::size_t index = m_values.index (ValueTypes::key (type));
                std::size_t list = m_values.index (ValueTypes::LIST);
                if (type.kind != model::Type::Kind::Node || list == 0)
                {
                    value = "this->template yyArg<" + std::to_string (index) + "> (" + arg + ")";
                }
                else if (index == 0)
                {
                    value = "this->template yyArg<" + std::to_string (list) + "> (" + arg + ")";
                }
                else
                {
                    value = "this->template yyNodeArg<ASTNode, " + std::to_string (index) + ", " +
                            std::to_string (list) + "> (" + arg + ")";
                }
            }
            // a value that goes to two parameters is copied
            int uses = 0;
            for (int a : rule.args)
            {
                uses += a == rule.args[param] ? 1 : 0;
            }
            if (type.ref == model::Type::Ref::RValue ||
                (type.ref == model::Type::Ref::None && uses == 1))
            {
                return "std::move (" + value + ")";
            }
            return value;
        }

        std::string
        HeaderWriter::position (const xtx::Position& p)
        {
            std::string expr = p.fromEnd ? "m_yyGroupLength - " + std::to_string (p.offset)
                                         : "std::size_t (" + std::to_string (p.offset) + ")";
            if (p.wholeChars)
            {
                expr = p.fromEnd
                           ? "yyPrevChars (m_yyGroupLength, " + std::to_string (p.offset) + ")"
                           : nextChars ("0", p.offset);
            }
            for (const xtx::Scan& s : p.scans)
            {
                std::string name = "yy_scan" + std::to_string (m_scans++);
                m_data.push_back (
                    array (name, "unsigned char", s.chars,
                           "Ranges of chars that end a part of a token, for yyGroupScan ()."));
                expr = "yyGroupScan (" + expr + ", " + name + ", " +
                       std::to_string (s.chars.size ()) + ")";
                if (s.skip != 0 && s.wholeChars)
                {
                    expr = nextChars (expr, s.skip);
                }
                else if (s.skip != 0)
                {
                    expr += " + " + std::to_string (s.skip);
                }
            }
            return expr;
        }

        json
        HeaderWriter::groupCases (const xtx::Lexer& lexer)
        {
            json r = json::array ();
            for (const xtx::Case& c : lexer.cases)
            {
                if (c.groups.empty ())
                {
                    continue;
                }
                json groups = json::array ();
                for (const xtx::Group& group : c.groups)
                {
                    // in this order, which numbers the tables
                    std::string start = position (group.start);
                    std::string end = position (group.end);
                    groups.push_back (
                        {{"name", stringLiteral (group.name)}, {"start", start}, {"end", end}});
                }
                r.push_back ({{"value", c.value}, {"groups", groups}});
            }
            return r;
        }
    }

    std::string
    baseMarker (const std::string& base)
    {
        return "// cookcc-cpp base: " + base;
    }

    std::string
    writeStub (const std::string& base)
    {
        return render ("stub", baseData (base));
    }

    std::string
    writeHeader (const model::Grammar& g, const xtx::Document& xtx, const xcc::XccDocument& xcc,
                 const std::string& source, Diagnostics& diags, unsigned addedLine)
    {
        HeaderWriter writer (g, xtx, xcc, diags, addedLine);
        return writer.write (source);
    }
}
