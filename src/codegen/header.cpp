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

#include "codegen/runtime.hpp"
#include "codegen/value_types.hpp"
#include "version.hpp"

#include <algorithm>
#include <map>
#include <set>
#include <string_view>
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
         * The values as the body of an array initializer, wrapped before column 100.
         */
        std::string
        values (const std::vector<long>& v, const std::string& indent)
        {
            std::string r;
            std::string line = indent;
            for (std::size_t i = 0; i < v.size (); ++i)
            {
                std::string item = std::to_string (v[i]) + (i + 1 < v.size () ? "," : "");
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
            if (line.size () > indent.size ())
            {
                r += line + "\n";
            }
            return r;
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
            // a backslash at the end of a // comment would continue it on the next line
            if (!r.empty () && r.back () == '\\')
            {
                r += " ";
            }
            return r;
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

        std::string
        placeholder (const std::string& base)
        {
            return "#ifdef __COOKCC__\n"
                   "// cookcc-cpp reads the grammar class with this placeholder instead of the "
                   "code below.\n"
                   "template <class Derived>\n"
                   "class " +
                   base +
                   "\n"
                   "{\n"
                   "public:\n"
                   "    struct ASTNode\n    {\n    };\n"
                   "    struct ASTListNode : ASTNode\n    {\n    };\n"
                   "    struct YYValue\n    {\n    };\n"
                   "    struct YYCaptured\n    {\n    };\n"
                   "    struct YYSymbol\n    {\n    };\n"
                   "};\n";
        }

        class HeaderWriter
        {
        public:
            HeaderWriter (const model::Grammar& g, const xtx::Document& xtx,
                          const xcc::XccDocument& xcc, Diagnostics& diags)
                : m_g (g)
                , m_xtx (xtx)
                , m_xcc (xcc)
                , m_diags (diags)
            {
            }

            std::string write (const std::string& source, unsigned addedLine);

        private:
            /** a line of the grammar file that an #include is added at, from 1; 0 if none */
            unsigned m_addedLine = 0;
            void writeLexer ();
            void writeTables (const xtx::Lexer& lexer);
            bool writeRows (const xtx::Lexer& lexer);
            void writeNext (const xtx::Lexer& lexer);
            void writeActions (const xtx::Lexer& lexer);
            void writeCase (const xtx::Case& c);
            void writeGroups (const xtx::Lexer& lexer);
            void writeValue ();
            void writeValueTypes ();
            void writeParser (const xtx::Parser& parser);
            void writeParserNext (const xtx::Parser& parser);
            void writeReduce (const xtx::Parser& parser);
            void writeInternalRule (const xtx::Rule& r);
            void writeArray (const xtx::Array& a, const std::string& prefix);
            std::string argument (const model::Rule& rule, std::size_t param,
                                  const model::Type& type) const;
            unsigned shownLine (const SourcePos& pos) const;
            void writeTokenValue ();
            std::string position (const xtx::Position& p, const std::string& prefix);
            std::string tokenValue (const model::TokenRef& t);
            const model::Lex* lexOf (const xtx::Case& c) const;

            const model::Grammar& m_g;
            const xtx::Document& m_xtx;
            const xcc::XccDocument& m_xcc;
            Diagnostics& m_diags;
            std::string m_out;
            /** what the number of a lexer state is multiplied by in the generated code */
            long m_row = 1;
            /** the members after the runtime: group and trail data */
            std::string m_data;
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
                    return t.text;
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

        std::string
        HeaderWriter::write (const std::string& source, unsigned addedLine)
        {
            m_addedLine = addedLine;
            const std::string& base = m_g.options.base;
            m_out += "// Generated by cookcc-cpp " + std::string (VERSION) + " from " +
                     commentText (source) + ", class " + m_g.qualifiedName + ". Do not edit.\n";
            m_out += baseMarker (base) + "\n";
            m_out += CLASS_MARKER + m_g.qualifiedName + "\n";
            m_out += SOURCE_MARKER + source + "\n";
            m_out += "#ifndef " + guardName (base) + "\n";
            m_out += "#define " + guardName (base) + "\n\n";
            m_out += placeholder (base);
            m_out += "#else\n\n";
            for (const char* h : {"algorithm", "cstddef", "cstdint", "cstdio", "cstring", "istream",
                                  "iterator", "memory", "stdexcept", "string", "string_view",
                                  "type_traits", "utility", "variant", "vector"})
            {
                m_out += "#include <" + std::string (h) + ">\n";
            }
            m_out += "\n";
            if (!m_values.find (m_g, m_xtx, m_xcc, m_xtx.parser ? &*m_xtx.parser : nullptr,
                                m_diags))
            {
                return "";
            }
            if (m_values.hasNodes ())
            {
                m_out += "// a file of cookcc-cpp, in its directory include\n"
                         "#include <cookcc/ast.hpp>\n\n";
            }
            m_out += "/**\n"
                     " * The " +
                     std::string (!m_xtx.parser  ? "lexer"
                                  : !m_xtx.lexer ? "parser"
                                                 : "lexer and parser") +
                     " of " + m_g.qualifiedName +
                     ". The grammar class derives from it:\n"
                     " * class " +
                     m_g.className + " : public " + base + "<" + m_g.className +
                     ">.\n"
                     " */\n";
            m_out += "template <class Derived>\n";
            m_out += "class " + base + "\n{\n";
            if (m_xtx.lexer)
            {
                writeLexer ();
            }
            if (m_xtx.parser)
            {
                writeParser (*m_xtx.parser);
            }
            m_out += "};\n";
            writeValueTypes ();
            m_out += "\n#endif // __COOKCC__\n#endif // " + guardName (base) + "\n";
            return m_diags.hasErrors () ? std::string () : m_out;
        }

        void
        HeaderWriter::writeLexer ()
        {
            const xtx::Lexer& lexer = *m_xtx.lexer;
            if (lexer.unicode || lexer.eob || lexer.position)
            {
                m_diags.error (m_g.pos, "CookCC wrote a lexer with unicode, eob or position, which "
                                        "cookcc-cpp does not generate yet");
                return;
            }
            if (const xtx::Array* next = lexer.array ("next"); next && lexer.table != "compressed")
            {
                // the accept value and the transitions
                m_row = next->columns + 1;
            }
            if (!lexer.states.empty ())
            {
                m_out += "public:\n    // lexer states\n";
                for (const xtx::State& s : lexer.states)
                {
                    m_out += "    static constexpr int " + s.name + " = " +
                             std::to_string (s.begin * m_row) + ";\n";
                }
                m_out += "\n";
            }
            m_out += "private:\n";
            bool groups = false;
            bool trailSplits = false;
            for (const xtx::Case& c : lexer.cases)
            {
                groups = groups || !c.groups.empty ();
                trailSplits = trailSplits || c.trailSplit.has_value ();
            }
            auto flag = [this] (const char* name, bool value)
            {
                m_out += std::string ("    static constexpr bool ") + name + " = " +
                         (value ? "true" : "false") + ";\n";
            };
            flag ("yy_backup", lexer.backup);
            flag ("yy_bol", lexer.bol);
            flag ("yy_bolStates", lexer.bolStates);
            flag ("yy_lineMode", lexer.lineMode);
            flag ("yy_yywrap", lexer.yywrap);
            flag ("yy_groups", groups);
            flag ("yy_trailSplits", trailSplits);
            auto stat = [&lexer] (const char* name)
            {
                auto it = lexer.stats.find (name);
                return it == lexer.stats.end () ? 0L : it->second;
            };
            m_out += "    // the symbol of the end of input\n";
            m_out += "    static constexpr int yy_eof = " + std::to_string (stat ("eof")) + ";\n";
            m_out +=
                "    static constexpr int yy_states = " + std::to_string (stat ("states")) + ";\n";
            m_out += "    // the numbers of the states are multiples of this\n";
            m_out += "    static constexpr int yy_row = " + std::to_string (m_row) + ";\n\n";
            if (!m_xtx.parser)
            {
                m_out += "    void yyResetParser () {}\n";
            }
            writeTokenValue ();
            writeTables (lexer);
            writeNext (lexer);
            writeActions (lexer);
            writeValue ();
            if (groups)
            {
                writeGroups (lexer);
            }
            m_out += LEXER_RUNTIME;
            if (!m_data.empty ())
            {
                m_out += "\n" + m_data;
            }
        }

        void
        HeaderWriter::writeArray (const xtx::Array& a, const std::string& prefix)
        {
            m_out += "    static constexpr " + elementType (a.min, a.max) + " " + prefix + a.name +
                     "[] = {\n";
            m_out += values (a.values, "        ");
            m_out += "    };\n";
            if (a.columns > 0)
            {
                m_out += "    static constexpr int " + prefix + a.name +
                         "Columns = " + std::to_string (a.columns) + ";\n";
            }
        }

        // the line once the #include is added, so that the next run writes the same
        unsigned
        HeaderWriter::shownLine (const SourcePos& pos) const
        {
            return pos.line + (m_addedLine > 0 && pos.line >= m_addedLine ? 1 : 0);
        }

        void
        HeaderWriter::writeTables (const xtx::Lexer& lexer)
        {
            if (lexer.table != "compressed")
            {
                if (!writeRows (lexer))
                {
                    m_diags.error (m_g.pos, "CookCC wrote a lexer table '" + lexer.table +
                                                "' with missing parts");
                }
                return;
            }
            for (const xtx::Array& a : lexer.arrays)
            {
                if (a.name == "nul")
                {
                    // the transitions on a \0 are only for the end-of-buffer marker
                    continue;
                }
                writeArray (a, "yy_");
            }
            m_out += "\n";
        }

        // The full and ecs tables as one array with a row for each state: its accept value, then
        // the state on each symbol. A state is the offset of its row, so that a transition is one
        // lookup without a multiplication, as in CookCC's Java lexers (cookcc PR 85).
        bool
        HeaderWriter::writeRows (const xtx::Lexer& lexer)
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
                writeArray (columns, "yy_");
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
            m_out +=
                "    // a row for each state: its accept value, then the state on each symbol\n";
            writeArray (rows, "yy_");
            m_out += "\n";
            return true;
        }

        void
        HeaderWriter::writeNext (const xtx::Lexer& lexer)
        {
            m_out +=
                "    static int yyAccept (int state)\n    {\n        return static_cast<int> (";
            m_out += lexer.table == "compressed" ? "yy_accept" : "yy_next";
            m_out += "[state]);\n    }\n\n";
            m_out += "    // the DFA state after state on symbol, 0 if none (table " + lexer.table +
                     ")\n";
            m_out += "    static int yyNext (int state, int symbol)\n    {\n";
            if (lexer.table == "full")
            {
                m_out += "        return static_cast<int> (yy_next[state + 1 + symbol]);\n";
            }
            else if (lexer.table == "ecs")
            {
                m_out += "        return static_cast<int> (yy_next[state + yy_ecs[symbol]]);\n";
            }
            else
            {
                m_out += "        int c = yy_ecs[symbol];\n";
                if (!lexer.array ("default"))
                {
                    m_out += "        return yy_check[c + yy_base[state]] == state ? "
                             "yy_next[c + yy_base[state]] : 0;\n";
                }
                else
                {
                    m_out += "        while (yy_check[c + yy_base[state]] != state)\n";
                    m_out += "        {\n";
                    m_out += "            state = yy_default[state];\n";
                    m_out += "            if (state >= yy_states)\n";
                    m_out += "            {\n";
                    m_out += std::string ("                c = ") +
                             (lexer.array ("meta") ? "yy_meta[c]" : "0") + ";\n";
                    m_out += "            }\n";
                    m_out += "        }\n";
                    m_out += "        return yy_next[c + yy_base[state]];\n";
                }
            }
            m_out += "    }\n\n";
        }

        void
        HeaderWriter::writeActions (const xtx::Lexer& lexer)
        {
            m_out += "    // runs the action of a case; true if it returns a token\n";
            m_out += "    bool yyAction (int yycase, int& yytoken)\n    {\n";
            m_out += "        switch (yycase)\n        {\n";
            for (const xtx::Case& c : lexer.cases)
            {
                writeCase (c);
            }
            m_out += "            default:\n";
            m_out += "                (void)yytoken;\n";
            m_out += "                throw std::logic_error (\"internal error in the lexer of " +
                     m_g.qualifiedName + "\");\n";
            m_out += "        }\n    }\n\n";
        }

        void
        HeaderWriter::writeCase (const xtx::Case& c)
        {
            const std::string in = "                ";
            if (!c.internal.empty ())
            {
                m_out +=
                    "            case " + std::to_string (c.value) + ": // " + c.internal + "\n";
                if (c.internal == "eof")
                {
                    m_out += in + "yytoken = 0;\n" + in + "return true;\n";
                }
                else
                {
                    m_out += in + "echo ();\n" + in + "return false;\n";
                }
                return;
            }
            const model::Lex* lex = lexOf (c);
            if (!lex)
            {
                m_diags.error (m_g.pos, "CookCC's case " + std::to_string (c.value) +
                                            " has the id '" + c.id + "', which names no lex tag");
                return;
            }
            const model::Method& method = m_g.methods[lex->method];
            m_out += "            case " + std::to_string (c.value) + ": // " + method.name +
                     ", line " + std::to_string (shownLine (lex->pos)) + ": " +
                     commentText (lex->pattern.text) + "\n";
            m_out += "            {\n";
            if (c.trail)
            {
                if (c.trail->wholeChars)
                {
                    m_diags.error (lex->pos,
                                   "trailing context in whole characters needs a "
                                   "Unicode lexer, which cookcc-cpp does not generate yet");
                }
                std::string length = std::to_string (c.trail->length);
                if (c.trail->fromEnd)
                {
                    m_out += in + "_yyLength -= " + length + ";\n";
                    m_out += in + "_yyMatchStart -= " + length + ";\n";
                }
                else
                {
                    m_out += in + "_yyLength = " + length + ";\n";
                    m_out += in + "_yyMatchStart = _yyTextStart + " + length + ";\n";
                }
            }
            else if (c.trailSplit)
            {
                std::string name = "yy_trail" + std::to_string (c.value);
                m_data += "    static constexpr unsigned short " + name + "Head[] = {\n" +
                          values (c.trailSplit->head, "        ") + "    };\n";
                m_data += "    static constexpr unsigned short " + name + "Tail[] = {\n" +
                          values (c.trailSplit->tail, "        ") + "    };\n";
                m_out += in + "_yyLength = yyTrailSplit (" + name + "Head, " + name + "Tail);\n";
                m_out += in + "_yyMatchStart = _yyTextStart + _yyLength;\n";
            }
            if (!c.groups.empty ())
            {
                m_out += in + "_yyGroupCase = " + std::to_string (c.value) + ";\n";
                m_out += in + "_yyGroupLength = _yyLength;\n";
            }
            std::string call = "self ()." + method.name + " ()";
            switch (lex->action)
            {
                case model::LexAction::Continue:
                    m_out += in + call + ";\n" + in + "return false;\n";
                    break;
                case model::LexAction::ReturnToken:
                    if (method.result.kind == model::Type::Kind::TokenEnum)
                    {
                        m_out += in + "yytoken = yyTokenValue (" + call + ");\n";
                    }
                    else
                    {
                        m_out += in + "yytoken = " + call + ";\n";
                    }
                    m_out += in + "return true;\n";
                    break;
                case model::LexAction::Token:
                    m_out += in + call + ";\n" + in + "yytoken = " + tokenValue (lex->token) + ";" +
                             tokenComment (lex->token) + "\n" + in + "return true;\n";
                    break;
                case model::LexAction::TokenWithValue:
                {
                    std::size_t index = m_values.index (ValueTypes::key (method.result));
                    m_out += in + "yyValueRef ().template emplace<" + std::to_string (index) +
                             "> (" + call + ");\n";
                    m_out += in + "yytoken = " + tokenValue (lex->token) + ";" +
                             tokenComment (lex->token) + "\n" + in + "return true;\n";
                    break;
                }
            }
            m_out += "            }\n";
        }

        void
        HeaderWriter::writeTokenValue ()
        {
            if (m_g.tokenEnum.empty ())
            {
                return;
            }
            // the enum is a member of the grammar class
            std::size_t colons = m_g.tokenEnum.rfind ("::");
            std::string name =
                colons == std::string::npos ? m_g.tokenEnum : m_g.tokenEnum.substr (colons + 2);
            m_out += "public:\n";
            m_out += "    /**\n     * CookCC's number of a token of " + m_g.tokenEnum +
                     ", as yyLex () returns it. A template, since\n     * Derived is not "
                     "complete here.\n     */\n";
            m_out += "    template <class Token>\n";
            m_out += "    static constexpr int yyTokenValue (Token token)\n    {\n";
            m_out += "        static_assert (std::is_same_v<Token, typename Derived::" + name +
                     ">, \"a token of " + m_g.tokenEnum + "\");\n";
            for (const model::TokenGroup& group : m_g.tokenGroups)
            {
                for (const model::Token& token : group.tokens)
                {
                    model::TokenRef ref;
                    ref.kind = model::TokenRef::Kind::Name;
                    ref.text = token.name;
                    ref.pos = token.pos;
                    m_out += "        if (token == Derived::" + name + "::" + token.name +
                             ")\n        {\n            return " + tokenValue (ref) +
                             ";\n        }\n";
                }
            }
            m_out += "        return -1;\n    }\n\nprivate:\n";
        }

        void
        HeaderWriter::writeValue ()
        {
            if (m_values.alternatives ().empty () && !m_xtx.parser)
            {
                return;
            }
            m_out += "    // the value of the last token; defined after the class, since its types "
                     "can be\n    // nested in Derived, which is not complete here\n";
            m_out += "    struct YYTypes;\n\npublic:\n";
            m_out += "    /**\n     * A value: a std::variant of std::monostate, for none, and the "
                     "types that the actions\n     * return. Use std::get, std::get_if and "
                     "std::visit on it.\n     */\n";
            m_out += "    struct YYValue;\n\n";
            if (m_values.hasNodes ())
            {
                m_out += "    /** The values of a group, such as (A B). */\n"
                         "    using ASTNode = cookcc::ASTNode<YYValue>;\n"
                         "    /** The values of a list, A* or A+. */\n"
                         "    using ASTListNode = cookcc::ASTListNode<YYValue>;\n\n";
            }
            m_out += "private:\n";
            m_out += "    std::unique_ptr<YYValue> _yyValue;\n\n";
            m_out += "    YYValue& yyValueRef ()\n    {\n";
            m_out += "        if (!_yyValue)\n        {\n";
            m_out += "            _yyValue = std::make_unique<YYValue> ();\n        }\n";
            m_out += "        return *_yyValue;\n    }\n\n";
            m_out += "public:\n";
            m_out +=
                "    /**\n     * The value of the last token, a std::variant of std::monostate and "
                "the types\n     * the lex actions return.\n     */\n";
            m_out += "    const auto& yyValue ()\n    {\n";
            m_out += "        return yyValueRef ();\n    }\n\n";
            m_out += "private:\n";
        }

        void
        HeaderWriter::writeValueTypes ()
        {
            const std::string& base = m_g.options.base;
            const std::vector<ValueTypes::Alternative>& types = m_values.alternatives ();
            if (types.empty () && !m_xtx.parser)
            {
                return;
            }
            m_out += "\n// the types the actions return, from the actions themselves, since their\n"
                     "// names can be nested in Derived or come after this header\n";
            m_out += "template <class Derived>\nstruct " + base + "<Derived>::YYTypes\n{\n";
            m_out += "    template <class T>\n    using yyBare = "
                     "std::remove_cv_t<std::remove_reference_t<T>>;\n\n";
            if (m_xtx.parser)
            {
                m_out += "    // the result of the overload with these parameters\n"
                         "    template <class... Params>\n    struct yySignature\n    {\n"
                         "        template <class Class, class Result>\n"
                         "        static Result result (Result (Class::*) (Params...));\n"
                         "        template <class Class, class Result>\n"
                         "        static Result result (Result (Class::*) (Params...) const);\n"
                         "        template <class Result>\n"
                         "        static Result result (Result (*) (Params...));\n    };\n\n";
            }
            std::string list = "std::monostate";
            for (std::size_t i = 0; i < types.size (); ++i)
            {
                std::string name = "yyType" + std::to_string (i + 1);
                m_out += "    using " + name + " = " + types[i].code + ";\n";
                list += ", " + name;
            }
            m_out += "    using variant = std::variant<" + list + ">;\n};\n";
            m_out += "\ntemplate <class Derived>\nstruct " + base +
                     "<Derived>::YYValue : YYTypes::variant\n{\n"
                     "    bool empty () const { return this->index () == 0; }\n};\n";
            if (m_xtx.parser)
            {
                std::string text = PARSER_TYPES;
                for (std::size_t at = 0; (at = text.find ("BASE", at)) != std::string::npos;
                     at += base.size ())
                {
                    text.replace (at, 4, base);
                }
                m_out += text;
            }
        }

        void
        HeaderWriter::writeParser (const xtx::Parser& parser)
        {
            if (!m_xtx.lexer)
            {
                writeTokenValue ();
                writeValue ();
                m_out += "public:\n    /** Starts over. */\n"
                         "    void reset () { yyResetParser (); }\n\nprivate:\n"
                         "    Derived& self () { return static_cast<Derived&> (*this); }\n";
            }
            auto stat = [&parser] (const char* name)
            {
                auto it = parser.stats.find (name);
                return std::to_string (it == parser.stats.end () ? 0L : it->second);
            };
            auto constant = [this] (const char* type, const char* name, const std::string& value)
            {
                m_out += std::string ("    static constexpr ") + type + " " + name + " = " + value +
                         ";\n";
            };
            m_out += "\n";
            constant ("bool", "yy_recovery", parser.recovery ? "true" : "false");
            constant ("bool", "yy_ignore", parser.ignore ? "true" : "false");
            constant ("bool", "yy_capture", parser.capture ? "true" : "false");
            constant ("int", "yy_maxTerminal", stat ("maxterminal"));
            constant ("int", "yy_parserStates", stat ("states"));
            m_out += "\n";
            for (const xtx::Array& a : parser.arrays)
            {
                if (a.name != "reverse")
                {
                    writeArray (a, "yy_parser_");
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
            m_out += "    static constexpr const char* yy_symbolNames[] = {\n";
            for (const std::string& name : names)
            {
                m_out += "        " + stringLiteral (name) + ",\n";
            }
            m_out += "    };\n\n";
            m_out += "    static const char* yyReadableName (int token)\n    {\n";
            std::string cases;
            for (const xtx::Token& t : m_xtx.tokens)
            {
                if (!t.readable.empty ())
                {
                    cases += "            case " + std::to_string (t.value) +
                             ":\n                return " + stringLiteral (t.readable) + ";\n";
                }
            }
            if (cases.empty ())
            {
                // MSVC warns about a switch without a case
                m_out += "        (void)token;\n        return nullptr;\n    }\n\n";
            }
            else
            {
                m_out += "        switch (token)\n        {\n" + cases +
                         "            default:\n                return nullptr;\n        }\n"
                         "    }\n\n";
            }
            writeParserNext (parser);
            writeReduce (parser);
            m_out += PARSER_RUNTIME;
        }

        void
        HeaderWriter::writeParserNext (const xtx::Parser& parser)
        {
            m_out += "    // the action of a state on the column of a token: a state to shift to, "
                     "minus a rule to\n    // reduce, or 0 for an error (table " +
                     parser.table + ")\n";
            m_out += "    static int yyParserAction (int state, int column)\n    {\n";
            if (parser.table == "ecs")
            {
                m_out += "        return yy_parser_next[state * yy_parser_nextColumns + column];\n";
            }
            else if (!parser.array ("default"))
            {
                m_out += "        int i = column + yy_parser_base[state];\n"
                         "        return yy_parser_check[i] == state ? yy_parser_next[i] : 0;\n";
            }
            else
            {
                m_out +=
                    "        while (yy_parser_check[column + yy_parser_base[state]] != state)\n"
                    "        {\n"
                    "            state = yy_parser_default[state];\n"
                    "            if (state >= yy_parserStates)\n"
                    "            {\n";
                m_out += std::string ("                column = ") +
                         (parser.array ("meta") ? "yy_parser_meta[column]" : "0") + ";\n";
                m_out += "            }\n"
                         "        }\n"
                         "        return yy_parser_next[column + yy_parser_base[state]];\n";
            }
            m_out += "    }\n\n";

            m_out += "    // the state after a state on the nonterminal of a rule\n";
            m_out += "    static int yyParserGoto (int state, int rule)\n    {\n";
            if (parser.table == "ecs")
            {
                m_out += "        return yy_parser_next[state * yy_parser_nextColumns + "
                         "yy_parser_lhs[rule]];\n";
            }
            else
            {
                auto it = parser.stats.find ("usedterminals");
                std::string add = std::to_string (parser.baseAdd);
                m_out += "        int column = yy_parser_lhs[rule] - " +
                         std::to_string (it == parser.stats.end () ? 0L : it->second) + ";\n";
                m_out += "        state += " + add + ";\n";
                if (!parser.array ("gotodefault"))
                {
                    m_out += "        int i = column + yy_parser_base[state];\n"
                             "        return yy_parser_check[i] == state ? yy_parser_next[i] : "
                             "0;\n";
                }
                else
                {
                    m_out +=
                        "        while (yy_parser_check[column + yy_parser_base[state]] != state)\n"
                        "        {\n"
                        "            state = yy_parser_gotodefault[state - " +
                        add +
                        "];\n"
                        "        }\n"
                        "        return yy_parser_next[column + yy_parser_base[state]];\n";
                }
            }
            m_out += "    }\n\n";
        }

        void
        HeaderWriter::writeReduce (const xtx::Parser& parser)
        {
            const std::string in = "                ";
            m_out += "    // runs the action of a rule; true if it ends the parse\n";
            m_out += "    bool yyReduce (int yyrule, int& yyresult)\n    {\n";
            m_out += "        (void)yyresult;\n";
            m_out += "        switch (yyrule)\n        {\n";
            for (const xtx::Rule& r : parser.rules)
            {
                std::string start = "            case " + std::to_string (r.value) + ": // ";
                const model::Rule* rule = ruleOf (m_g, m_xcc, r);
                if (!rule)
                {
                    if (r.internal.empty ())
                    {
                        m_diags.error (m_g.pos, "CookCC's rule " + std::to_string (r.value) +
                                                    " has the id '" + r.id +
                                                    "', which names no rule tag");
                        return;
                    }
                    m_out += start + commentText (r.lhs + " : " + r.terms) + "\n";
                    writeInternalRule (r);
                    m_out += in + "return false;\n";
                    continue;
                }

                const model::Method& method = m_g.methods[rule->method];
                m_out += start + method.name + ", line " + std::to_string (shownLine (rule->pos)) +
                         ": " + commentText (rule->lhs + " : " + rule->rhs.text) + "\n";
                std::string call = "self ()." + method.name + " (";
                for (std::size_t i = 0; i < rule->args.size (); ++i)
                {
                    call += (i == 0 ? "" : ", ") + argument (*rule, i, method.params[i].type);
                }
                call += ")";
                switch (rule->action)
                {
                    case model::RuleAction::NoValue:
                        m_out += in + call + ";\n" + in + "return false;\n";
                        break;
                    case model::RuleAction::EndParse:
                        m_out += in + "yyresult = " + call + ";\n" + in + "return true;\n";
                        break;
                    case model::RuleAction::Value:
                        m_out += in + "yyValueRef ().template emplace<" +
                                 std::to_string (m_values.index (ValueTypes::key (method.result))) +
                                 "> (" + call + ");\n" + in + "return false;\n";
                        break;
                }
            }
            m_out += "            default:\n";
            m_out += "                throw std::logic_error (\"internal error in the parser of " +
                     m_g.qualifiedName + "\");\n";
            m_out += "        }\n    }\n";
        }

        /**
         * The action of a production that CookCC added for the operators ?, *, +, | and ( ), with
         * the values that its Java template gives them.
         */
        void
        HeaderWriter::writeInternalRule (const xtx::Rule& r)
        {
            const std::string in = "                ";
            const std::string count = std::to_string (r.symbols.size ());
            const char* key = ValueTypes::made (r);
            if (!key)
            {
                if (!r.symbols.empty ())
                {
                    m_out += in + "yyValueRef () = std::move (yyArgValue (1));\n";
                }
                return;
            }
            const std::string node =
                std::string (key) + ", " + std::to_string (m_values.index (key));
            if (key == ValueTypes::LIST && !r.symbols.empty () && r.symbols[0] == r.symbol)
            {
                m_out += in + "this->template yyAppendNode<" + node + "> (" + count + ");\n";
            }
            else
            {
                m_out += in + "this->template yyMakeNode<" + node + "> (" +
                         std::to_string (r.symbol) + ", " + stringLiteral (r.lhs) + ", " +
                         std::to_string (r.value) + ", " + count + ");\n";
            }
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
        HeaderWriter::position (const xtx::Position& p, const std::string& prefix)
        {
            if (p.wholeChars)
            {
                m_diags.error (m_g.pos, "a named group in whole characters needs a Unicode lexer, "
                                        "which cookcc-cpp does not generate yet");
            }
            std::string expr = p.fromEnd ? "_yyGroupLength - " + std::to_string (p.offset)
                                         : "std::size_t (" + std::to_string (p.offset) + ")";
            for (const xtx::Scan& s : p.scans)
            {
                if (s.wholeChars)
                {
                    m_diags.error (m_g.pos, "a named group in whole characters needs a Unicode "
                                            "lexer, which cookcc-cpp does not generate yet");
                }
                std::string name = prefix + std::to_string (m_scans++);
                m_data += "    static constexpr unsigned char " + name + "[] = {\n" +
                          values (s.chars, "        ") + "    };\n";
                expr = "yyGroupScan (" + expr + ", " + name + ", " +
                       std::to_string (s.chars.size ()) + ")";
                if (s.skip != 0)
                {
                    expr += " + " + std::to_string (s.skip);
                }
            }
            return expr;
        }

        void
        HeaderWriter::writeGroups (const xtx::Lexer& lexer)
        {
            m_out += "public:\n";
            m_out += "    /**\n     * The text of a named group of the current token.\n     */\n";
            m_out += "    std::string_view yyText (std::string_view name) const\n    {\n";
            m_out += "        switch (_yyGroupCase)\n        {\n";
            for (const xtx::Case& c : lexer.cases)
            {
                if (c.groups.empty ())
                {
                    continue;
                }
                m_out += "            case " + std::to_string (c.value) + ":\n";
                for (const xtx::Group& group : c.groups)
                {
                    m_out += "                if (name == " + stringLiteral (group.name) + ")\n";
                    m_out += "                {\n";
                    m_out += "                    return yyGroupText (" +
                             position (group.start, "yy_scan") + ",\n";
                    m_out += "                                        " +
                             position (group.end, "yy_scan") + ");\n";
                    m_out += "                }\n";
                }
                m_out += "                break;\n";
            }
            m_out += "            default:\n                break;\n";
            m_out += "        }\n";
            m_out +=
                "        throw std::invalid_argument (\"The matched pattern has no group named \" "
                "+ std::string (name) + \".\");\n";
            m_out += "    }\n\n";
            m_out += "private:\n";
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
        return "// Written by cookcc-cpp " + std::string (VERSION) +
               " as a stand-in until it writes the real header.\n" + baseMarker (base) + "\n" +
               "#ifndef " + guardName (base) + "\n#define " + guardName (base) + "\n\n" +
               placeholder (base) +
               "#else\n#error \"run cookcc-cpp to write this header\"\n#endif // __COOKCC__\n"
               "#endif // " +
               guardName (base) + "\n";
    }

    std::string
    writeHeader (const model::Grammar& g, const xtx::Document& xtx, const xcc::XccDocument& xcc,
                 const std::string& source, Diagnostics& diags, unsigned addedLine)
    {
        HeaderWriter writer (g, xtx, xcc, diags);
        return writer.write (source, addedLine);
    }
}
