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
#include "codegen/value_types.hpp"

#include <map>
#include <set>

namespace cookcc::codegen
{
    namespace
    {
        /** A value that a symbol can have. */
        struct Source
        {
            /** empty for no value */
            std::string key;
            std::string spelling;
            /** where the value, or the lack of one, comes from; no file if nowhere */
            SourcePos pos;
        };

        class SymbolTypes
        {
        public:
            SymbolTypes (const model::Grammar& g, const xtx::Document& xtx,
                         const xcc::XccDocument& xcc, const xtx::Parser& parser);

            /** The different values of a symbol, at least one. */
            std::vector<Source> of (long symbol) const;
            std::string name (long symbol) const;

        private:
            void collect (long symbol, std::set<long>& seen, std::map<std::string, Source>& out,
                          std::vector<std::string>& order) const;

            const model::Grammar& m_g;
            const xcc::XccDocument& m_xcc;
            const xtx::Parser& m_parser;
            std::map<long, std::vector<const model::Lex*>> m_tokens;
            std::map<long, std::vector<const xtx::Rule*>> m_rules;
        };

        SymbolTypes::SymbolTypes (const model::Grammar& g, const xtx::Document& xtx,
                                  const xcc::XccDocument& xcc, const xtx::Parser& parser)
            : m_g (g)
            , m_xcc (xcc)
            , m_parser (parser)
        {
            for (const model::Lex& lex : g.lexes)
            {
                if (lex.token.kind == model::TokenRef::Kind::Char)
                {
                    m_tokens[charValue (lex.token.text)].push_back (&lex);
                }
                else if (lex.token.kind == model::TokenRef::Kind::Name)
                {
                    for (const xtx::Token& t : xtx.tokens)
                    {
                        if (t.name == lex.token.text)
                        {
                            m_tokens[t.value].push_back (&lex);
                        }
                    }
                }
            }
            for (const xtx::Rule& r : parser.rules)
            {
                m_rules[r.symbol].push_back (&r);
            }
        }

        std::string
        SymbolTypes::name (long symbol) const
        {
            for (const xtx::Symbol& s : m_parser.symbols)
            {
                if (s.value == symbol)
                {
                    return s.name;
                }
            }
            if (symbol == 1)
            {
                return "error";
            }
            return symbol > 32 && symbol < 127 ? "'" + std::string (1, (char)symbol) + "'"
                                               : "character " + std::to_string (symbol);
        }

        void
        SymbolTypes::collect (long symbol, std::set<long>& seen, std::map<std::string, Source>& out,
                              std::vector<std::string>& order) const
        {
            if (!seen.insert (symbol).second)
            {
                return;
            }
            auto add =
                [&] (const std::string& key, const std::string& spelling, const SourcePos& pos)
            {
                if (out.emplace (key, Source{key, spelling, pos}).second)
                {
                    order.push_back (key);
                }
            };
            auto rules = m_rules.find (symbol);
            if (rules == m_rules.end ())
            {
                auto lexes = m_tokens.find (symbol);
                if (lexes == m_tokens.end ())
                {
                    add ("", "", {});
                    return;
                }
                for (const model::Lex* lex : lexes->second)
                {
                    const model::Type& t = m_g.methods[lex->method].result;
                    bool value = lex->action == model::LexAction::TokenWithValue;
                    add (value ? ValueTypes::key (t) : "", value ? t.spelling : "", lex->pos);
                }
                return;
            }
            for (const xtx::Rule* r : rules->second)
            {
                if (const model::Rule* rule = ruleOf (m_g, m_xcc, *r))
                {
                    const model::Type& t = m_g.methods[rule->method].result;
                    if (rule->action == model::RuleAction::Value)
                    {
                        add (ValueTypes::key (t), t.spelling, rule->pos);
                    }
                    else if (rule->action == model::RuleAction::NoValue)
                    {
                        add ("", "", rule->pos);
                    }
                    // with value = false, the parse ends in the action: its symbol is never used
                }
                else if (const char* node = ValueTypes::made (*r))
                {
                    add (node, node, {});
                }
                else if (r->symbols.empty ())
                {
                    add ("", "", {});
                }
                else
                {
                    collect (r->symbols[0], seen, out, order);
                }
            }
        }

        std::vector<Source>
        SymbolTypes::of (long symbol) const
        {
            std::set<long> seen;
            std::map<std::string, Source> out;
            std::vector<std::string> order;
            collect (symbol, seen, out, order);
            std::vector<Source> r;
            for (const std::string& key : order)
            {
                r.push_back (out[key]);
            }
            return r;
        }

        std::string
        at (const SourcePos& pos)
        {
            return pos.file.empty () ? "" : " (" + pos.str () + ")";
        }

        bool
        isStringView (const model::Type& type)
        {
            // libc++ calls basic_string_view<char> std::string_view; an inline namespace can be in
            // between
            std::string name = type.canonical.substr (0, type.canonical.find ('<'));
            std::size_t colons = name.rfind ("::");
            if (colons == std::string::npos || name.rfind ("std::", 0) != 0)
            {
                return false;
            }
            std::string last = name.substr (colons + 2);
            return last == "basic_string_view" || last == "string_view";
        }

        bool
        checkArguments (const model::Grammar& g, const model::Rule& rule, const xtx::Rule& r,
                        const SymbolTypes& types, Diagnostics& diags)
        {
            const model::Method& method = g.methods[rule.method];
            bool ok = true;
            for (std::size_t i = 0; i < rule.args.size (); ++i)
            {
                const model::Param& param = method.params[i];
                if (param.type.kind == model::Type::Kind::AnyValue)
                {
                    continue;
                }
                std::size_t arg = (std::size_t)rule.args[i] - 1;
                if (arg >= r.symbols.size ())
                {
                    // alternatives at the top of a rule can have different lengths
                    diags.error (rule.pos, "args position " + std::to_string (arg + 1) +
                                               " is out of range: the rule's right hand side has " +
                                               std::to_string (r.symbols.size ()) + " symbols");
                    ok = false;
                    continue;
                }
                std::vector<Source> sources = types.of (r.symbols[arg]);
                std::string what = "parameter " + std::to_string (i + 1) +
                                   (param.name.empty () ? "" : " ('" + param.name + "')") +
                                   " of '" + method.name + "' takes '" + param.type.spelling +
                                   "', but symbol " + std::to_string (arg + 1) + " of the rule, " +
                                   types.name (r.symbols[arg]);
                std::string want = ValueTypes::key (param.type);
                const Source* other = nullptr;
                bool match = false;
                for (const Source& s : sources)
                {
                    // a list is a node
                    if (s.key == want || (want == ValueTypes::NODE && s.key == ValueTypes::LIST))
                    {
                        match = true;
                    }
                    else if (!other)
                    {
                        other = &s;
                    }
                }
                if (!other)
                {
                    continue;
                }
                ok = false;
                std::string message = what + ", ";
                if (other->key.empty ())
                {
                    message += match || sources.size () > 1 ? "can have no value" : "has no value";
                }
                else
                {
                    message += std::string (match || sources.size () > 1 ? "can be '" : "is '") +
                               other->spelling + "'";
                }
                message += at (other->pos);
                if (match || sources.size () > 1)
                {
                    message += "; a parameter of type YYValue takes any value";
                }
                diags.error (rule.pos, message);
            }
            return ok;
        }
    }

    const char* const ValueTypes::NODE = "ASTNode";
    const char* const ValueTypes::LIST = "ASTListNode";

    const char*
    ValueTypes::made (const xtx::Rule& rule)
    {
        if (rule.internal.empty ())
        {
            return nullptr;
        }
        if (rule.internal == "*" || rule.internal == "+")
        {
            return LIST;
        }
        bool empty = rule.internal == "?" && rule.symbols.empty ();
        bool one = (rule.internal == "?" || rule.internal == "|") && rule.symbols.size () == 1;
        return empty || one ? nullptr : NODE;
    }

    std::string
    ValueTypes::key (const model::Type& type)
    {
        switch (type.kind)
        {
            case model::Type::Kind::Node:
                return NODE;
            case model::Type::Kind::ListNode:
                return LIST;
            default:
                return type.canonical;
        }
    }

    std::size_t
    ValueTypes::index (const std::string& key) const
    {
        for (std::size_t i = 0; i < m_alternatives.size (); ++i)
        {
            if (m_alternatives[i].key == key)
            {
                return i + 1;
            }
        }
        return 0;
    }

    bool
    ValueTypes::add (const std::string& key, const std::string& code)
    {
        if (index (key) != 0)
        {
            return false;
        }
        m_alternatives.push_back ({key, code});
        return true;
    }

    const model::Rule*
    ruleOf (const model::Grammar& g, const xcc::XccDocument& xcc, const xtx::Rule& rule)
    {
        auto it = xcc.ids.find (rule.id);
        if (it == xcc.ids.end () || it->second.kind != xcc::Origin::Kind::Rule ||
            it->second.index >= g.rules.size ())
        {
            return nullptr;
        }
        return &g.rules[it->second.index];
    }

    int
    charValue (const std::string& literal)
    {
        if (literal.size () < 3 || literal.front () != '\'' || literal.back () != '\'')
        {
            return -1;
        }
        std::string s = literal.substr (1, literal.size () - 2);
        if (s.size () == 1)
        {
            return (unsigned char)s[0];
        }
        if (s[0] != '\\')
        {
            return -1;
        }
        static const std::map<char, int> SIMPLE = {
            {'n', '\n'}, {'t', '\t'},  {'r', '\r'},  {'a', '\a'}, {'b', '\b'}, {'f', '\f'},
            {'v', '\v'}, {'\\', '\\'}, {'\'', '\''}, {'"', '"'},  {'?', '?'}};
        auto it = SIMPLE.find (s[1]);
        if (s.size () == 2 && it != SIMPLE.end ())
        {
            return it->second;
        }
        int base = s[1] == 'x' ? 16 : 8;
        int value = 0;
        for (std::size_t i = base == 16 ? 2 : 1; i < s.size (); ++i)
        {
            char c = s[i];
            int digit = c >= '0' && c <= '9'   ? c - '0'
                        : c >= 'a' && c <= 'f' ? c - 'a' + 10
                        : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                               : 16;
            if (digit >= base)
            {
                return -1;
            }
            value = value * base + digit;
            if (value > 0xff)
            {
                return -1;
            }
        }
        return value;
    }

    bool
    ValueTypes::find (const model::Grammar& g, const xtx::Document& xtx,
                      const xcc::XccDocument& xcc, const xtx::Parser* parser, Diagnostics& diags)
    {
        bool ok = true;
        for (const model::Lex& lex : g.lexes)
        {
            if (lex.action == model::LexAction::TokenWithValue)
            {
                const model::Method& m = g.methods[lex.method];
                if (parser && isStringView (m.result))
                {
                    // the parser reads the next token before most rules use the value, and
                    // that moves or overwrites the text in the lexer's buffer
                    diags.error (lex.pos, "'" + m.name + "' returns '" + m.result.spelling +
                                              "', whose text can change before a rule uses it; "
                                              "return std::string");
                    ok = false;
                }
                add (key (m.result),
                     "yyBare<decltype (std::declval<Derived&> ()." + m.name + " ())>");
            }
        }
        if (!parser)
        {
            return true;
        }

        SymbolTypes types (g, xtx, xcc, *parser);
        std::vector<const model::Rule*> pending;
        for (const xtx::Rule& r : parser->rules)
        {
            if (const char* node = ValueTypes::made (r))
            {
                add (node, node);
            }
            if (const model::Rule* rule = ruleOf (g, xcc, r))
            {
                ok = checkArguments (g, *rule, r, types, diags) && ok;
                if (rule->action == model::RuleAction::Value)
                {
                    pending.push_back (rule);
                    if (g.methods[rule->method].result.kind == model::Type::Kind::AnyValue)
                    {
                        diags.error (rule->pos, "'" + g.methods[rule->method].name +
                                                    "' returns YYValue; an action returns a value "
                                                    "of one type");
                        ok = false;
                    }
                }
            }
        }
        if (!ok)
        {
            return false;
        }

        // An action's type is taken from the action, found by its parameters, whose types come
        // from other actions: each one after those it needs. A nonterminal that can be made at
        // all has a rule whose symbols can be made without it, so this ends with all types.
        for (bool more = true; more;)
        {
            more = false;
            for (const model::Rule* rule : pending)
            {
                const model::Method& m = g.methods[rule->method];
                if (index (key (m.result)) != 0)
                {
                    continue;
                }
                std::string params;
                bool known = true;
                for (const model::Param& p : m.params)
                {
                    std::string type;
                    switch (p.type.kind)
                    {
                        case model::Type::Kind::AnyValue:
                            type = "YYValue";
                            break;
                        case model::Type::Kind::Node:
                        case model::Type::Kind::ListNode:
                            type = key (p.type);
                            break;
                        default:
                        {
                            std::size_t i = index (key (p.type));
                            known = known && i != 0;
                            type = "yyType" + std::to_string (i);
                            break;
                        }
                    }
                    params += params.empty () ? "" : ", ";
                    if (p.type.ref != model::Type::Ref::None && p.type.isConst)
                    {
                        params += "const ";
                    }
                    params += type;
                    params += p.type.ref == model::Type::Ref::LValue   ? "&"
                              : p.type.ref == model::Type::Ref::RValue ? "&&"
                                                                       : "";
                }
                if (known)
                {
                    // an int needs no lookup, which an overload without a tag can make ambiguous
                    std::string code = "int";
                    if (m.result.kind != model::Type::Kind::Int)
                    {
                        code = "yyBare<decltype (yySignature<" + params +
                               ">::result (&Derived::" + m.name + "))>";
                    }
                    add (key (m.result), code);
                    more = true;
                }
            }
        }
        for (const model::Rule* rule : pending)
        {
            if (index (key (g.methods[rule->method].result)) == 0)
            {
                diags.error (rule->pos, "the value of '" + rule->lhs +
                                            "' can never be made: each of its rules needs one");
                return false;
            }
        }
        return ok;
    }
}
