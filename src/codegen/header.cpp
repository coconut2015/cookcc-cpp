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
#include "version.hpp"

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
            void writeNext (const xtx::Lexer& lexer);
            void writeActions (const xtx::Lexer& lexer);
            void writeCase (const xtx::Case& c);
            void writeGroups (const xtx::Lexer& lexer);
            void writeValue ();
            void writeTokenValue ();
            std::string position (const xtx::Position& p, const std::string& prefix);
            std::string tokenValue (const model::TokenRef& t);
            const model::Lex* lexOf (const xtx::Case& c) const;

            const model::Grammar& m_g;
            const xtx::Document& m_xtx;
            const xcc::XccDocument& m_xcc;
            Diagnostics& m_diags;
            std::string m_out;
            /** the members after the runtime: group and trail data */
            std::string m_data;
            /** the alternative of the value variant for each canonical type */
            std::map<std::string, std::size_t> m_valueIndex;
            std::vector<const model::Lex*> m_valueLexes;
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
                                  "memory", "stdexcept", "string", "string_view", "type_traits",
                                  "utility", "variant", "vector"})
            {
                m_out += "#include <" + std::string (h) + ">\n";
            }
            m_out += "\n";
            m_out += "/**\n"
                     " * The lexer of " +
                     m_g.qualifiedName +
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
            m_out += "};\n";
            if (!m_valueLexes.empty ())
            {
                m_out += "\ntemplate <class Derived>\n";
                m_out += "struct " + base + "<Derived>::YYValue\n{\n";
                m_out +=
                    "    // the types the lex actions return, from the actions themselves, since "
                    "their\n    // names can be nested in Derived\n";
                m_out += "    using type = std::variant<std::monostate";
                for (const model::Lex* lex : m_valueLexes)
                {
                    m_out += ",\n        std::remove_cv_t<std::remove_reference_t<decltype "
                             "(std::declval<Derived&> ()." +
                             m_g.methods[lex->method].name + " ())>>";
                }
                m_out += ">;\n    type value;\n};\n";
            }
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
            if (!lexer.states.empty ())
            {
                m_out += "public:\n    // lexer states\n";
                for (const xtx::State& s : lexer.states)
                {
                    m_out += "    static constexpr int " + s.name + " = " +
                             std::to_string (s.begin) + ";\n";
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
            m_out += "    static constexpr int yy_states = " + std::to_string (stat ("states")) +
                     ";\n\n";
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
        HeaderWriter::writeTables (const xtx::Lexer& lexer)
        {
            for (const xtx::Array& a : lexer.arrays)
            {
                if (a.name == "nul")
                {
                    // the transitions on a \0 are only for the end-of-buffer marker
                    continue;
                }
                m_out += "    static constexpr " + elementType (a.min, a.max) + " yy_" + a.name +
                         "[] = {\n";
                m_out += values (a.values, "        ");
                m_out += "    };\n";
                if (a.columns > 0)
                {
                    m_out += "    static constexpr int yy_" + a.name +
                             "Columns = " + std::to_string (a.columns) + ";\n";
                }
            }
            m_out += "\n";
        }

        void
        HeaderWriter::writeNext (const xtx::Lexer& lexer)
        {
            m_out += "    // the DFA state after state on symbol, 0 if none (table " + lexer.table +
                     ")\n";
            m_out += "    static int yyNext (int state, int symbol)\n    {\n";
            if (lexer.table == "full")
            {
                m_out += "        return yy_next[state * yy_nextColumns + symbol];\n";
            }
            else if (lexer.table == "ecs")
            {
                m_out += "        return yy_next[state * yy_nextColumns + yy_ecs[symbol]];\n";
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
            // the value types first, so that each lex knows its alternative
            for (const model::Lex& lex : m_g.lexes)
            {
                if (lex.action == model::LexAction::TokenWithValue)
                {
                    const model::Type& t = m_g.methods[lex.method].result;
                    if (m_valueIndex.emplace (t.canonical, m_valueLexes.size () + 1).second)
                    {
                        m_valueLexes.push_back (&lex);
                    }
                }
            }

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
            // the line once the #include is added, so that the next run writes the same
            unsigned line = lex->pos.line;
            if (m_addedLine > 0 && line >= m_addedLine)
            {
                ++line;
            }
            m_out += "            case " + std::to_string (c.value) + ": // " + method.name +
                     ", line " + std::to_string (line) + ": " + commentText (lex->pattern.text) +
                     "\n";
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
                    std::size_t index = m_valueIndex[method.result.canonical];
                    m_out += in + "yyValueRef ().value.template emplace<" + std::to_string (index) +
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
            m_out += "public:\n";
            m_out += "    /**\n     * CookCC's number of a token of " + m_g.tokenEnum +
                     ", as yyLex () returns it. A template, since\n     * Derived is not "
                     "complete here.\n     */\n";
            m_out += "    template <class Token>\n";
            m_out += "    static constexpr int yyTokenValue (Token token)\n    {\n";
            m_out +=
                "        static_assert (std::is_same_v<Token, typename Derived::" + m_g.tokenEnum +
                ">, \"a token of " + m_g.tokenEnum + "\");\n";
            for (const model::TokenGroup& group : m_g.tokenGroups)
            {
                for (const model::Token& token : group.tokens)
                {
                    model::TokenRef ref;
                    ref.kind = model::TokenRef::Kind::Name;
                    ref.text = token.name;
                    ref.pos = token.pos;
                    m_out += "        if (token == Derived::" + m_g.tokenEnum + "::" + token.name +
                             ")\n        {\n            return " + tokenValue (ref) +
                             ";\n        }\n";
                }
            }
            m_out += "        return -1;\n    }\n\nprivate:\n";
        }

        void
        HeaderWriter::writeValue ()
        {
            if (m_valueLexes.empty ())
            {
                return;
            }
            m_out += "    // the value of the last token; defined after the class, since its types "
                     "can be\n    // nested in Derived, which is not complete here\n";
            m_out += "    struct YYValue;\n";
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
            m_out += "        return yyValueRef ().value;\n    }\n\n";
            m_out += "private:\n";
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
