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
#include "model/grammar.hpp"

#include <cstdio>

namespace cookcc::model
{
    const Token*
    Grammar::findToken (const std::string& name) const
    {
        for (const TokenGroup& group : tokenGroups)
        {
            for (const Token& token : group.tokens)
            {
                if (token.name == name)
                {
                    return &token;
                }
            }
        }
        return nullptr;
    }

    namespace
    {
        std::string
        quote (const std::string& s)
        {
            std::string r = "\"";
            for (unsigned char c : s)
            {
                switch (c)
                {
                    case '\\':
                        r += "\\\\";
                        break;
                    case '"':
                        r += "\\\"";
                        break;
                    case '\n':
                        r += "\\n";
                        break;
                    case '\t':
                        r += "\\t";
                        break;
                    case '\r':
                        r += "\\r";
                        break;
                    default:
                        if (c < 0x20 || c == 0x7f)
                        {
                            char buf[8];
                            std::snprintf (buf, sizeof (buf), "\\x%02x", c);
                            r += buf;
                        }
                        else
                        {
                            r += (char)c;
                        }
                        break;
                }
            }
            return r + "\"";
        }

        std::string
        join (const std::vector<std::string>& list, const char* separator)
        {
            std::string r;
            for (const std::string& s : list)
            {
                if (!r.empty ())
                {
                    r += separator;
                }
                r += s;
            }
            return r;
        }

        const char*
        assocName (Assoc assoc)
        {
            switch (assoc)
            {
                case Assoc::Left:
                    return "left";
                case Assoc::Right:
                    return "right";
                case Assoc::Nonassoc:
                    return "nonassoc";
                case Assoc::Group:
                    return "group";
                case Assoc::None:
                    break;
            }
            return "none";
        }

        std::string
        typeName (const Type& type)
        {
            std::string r = type.isConst ? "const " : "";
            r += type.spelling;
            if (type.ref == Type::Ref::LValue)
            {
                r += "&";
            }
            else if (type.ref == Type::Ref::RValue)
            {
                r += "&&";
            }
            return r;
        }

        std::string
        tokenRef (const TokenRef& ref)
        {
            switch (ref.kind)
            {
                case TokenRef::Kind::None:
                    return "-";
                case TokenRef::Kind::Eof:
                    return "$";
                case TokenRef::Kind::Error:
                    return "error";
                case TokenRef::Kind::Name:
                case TokenRef::Kind::Char:
                    break;
            }
            return ref.text;
        }

        const char*
        lexActionName (LexAction action)
        {
            switch (action)
            {
                case LexAction::Continue:
                    return "continue";
                case LexAction::ReturnToken:
                    return "return-token";
                case LexAction::Token:
                    return "token";
                case LexAction::TokenWithValue:
                    return "token-value";
            }
            return "?";
        }

        const char*
        ruleActionName (RuleAction action)
        {
            switch (action)
            {
                case RuleAction::NoValue:
                    return "no-value";
                case RuleAction::EndParse:
                    return "end-parse";
                case RuleAction::Value:
                    return "value";
            }
            return "?";
        }
    }

    std::string
    dump (const Grammar& g)
    {
        std::string r;
        r += "grammar " + g.qualifiedName + " " + g.pos.str () + "\n";
        r += "option lexer_table=" + g.options.lexerTable +
             " parser_table=" + g.options.parserTable +
             " line_mode=" + (g.options.lineMode ? "true" : "false") +
             " bol=" + (g.options.bol ? "true" : "false") +
             " warn_backup=" + (g.options.warnBackup ? "true" : "false") +
             " yywrap=" + (g.options.yywrap ? "true" : "false") +
             " base=" + (g.options.base.empty () ? "-" : g.options.base) +
             (g.options.recovery ? "" : " recovery=false") +
             (g.options.longTokens ? "" : " long_tokens=false") +
             (g.options.position ? " position=true" : "") + (g.options.utf8 ? " utf8=true" : "") +
             " output=" + (g.options.output.text.empty () ? "-" : g.options.output.text) +
             " start=" + (g.options.start.empty () ? "-" : g.options.start) + "\n";

        if (!g.tokenEnum.empty ())
        {
            r += "tokens " + g.tokenEnum + (g.tokenEnumScoped ? " scoped " : " unscoped ") +
                 g.tokenEnumPos.str () + "\n";
            for (const TokenGroup& group : g.tokenGroups)
            {
                r += std::string ("  ") + assocName (group.assoc);
                if (group.assoc != Assoc::None)
                {
                    r += " " + group.pos.str ();
                }
                r += ":";
                for (const Token& token : group.tokens)
                {
                    r += " " + token.name + "=" + std::to_string (token.value);
                }
                r += "\n";
            }
        }

        for (const Shortcut& s : g.shortcuts)
        {
            r += "shortcut " + s.name + " " + s.pos.str () + " pattern=" + quote (s.pattern.text) +
                 "\n";
        }

        for (const Method& m : g.methods)
        {
            r += "method " + m.name + " " + m.pos.str () + ": " + (m.isStatic ? "static " : "") +
                 typeName (m.result) + " (";
            for (std::size_t i = 0; i < m.params.size (); ++i)
            {
                if (i > 0)
                {
                    r += ", ";
                }
                r += typeName (m.params[i].type);
                if (!m.params[i].name.empty ())
                {
                    r += " " + m.params[i].name;
                }
            }
            r += ")\n";
        }

        for (const Lex& lex : g.lexes)
        {
            r += "lex l" + std::to_string (lex.id) + " " + lex.pos.str () +
                 " method=" + g.methods[lex.method].name + " pattern=" + quote (lex.pattern.text) +
                 " states=" + join (lex.states, ",") +
                 " nocase=" + (lex.nocase ? "true" : "false") + " token=" + tokenRef (lex.token) +
                 " action=" + lexActionName (lex.action) + "\n";
        }

        for (const Rule& rule : g.rules)
        {
            std::vector<std::string> args;
            for (int a : rule.args)
            {
                args.push_back (std::to_string (a));
            }
            r += "rule r" + std::to_string (rule.id) + " " + rule.pos.str () +
                 " method=" + g.methods[rule.method].name + " lhs=" + rule.lhs +
                 " rhs=" + quote (rule.rhs.text) +
                 " args=" + (args.empty () ? "-" : join (args, ",")) +
                 " precedence=" + tokenRef (rule.precedence) +
                 " action=" + ruleActionName (rule.action) + "\n";
        }

        for (const Ignore& ignore : g.ignores)
        {
            r += "ignore " + ignore.pos.str () + " list=" + join (ignore.list, ",") +
                 " capture=" + (ignore.capture.empty () ? "-" : join (ignore.capture, ",")) + "\n";
        }
        return r;
    }
}
