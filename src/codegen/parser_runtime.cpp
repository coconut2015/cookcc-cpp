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
#include "codegen/runtime.hpp"

namespace cookcc::codegen
{
    const char* const PARSER_RUNTIME = R"cookcc(
public:
    /**
     * The value of a part of a rule with the operators *, + or ( ): the values of its symbols. A
     * list of groups, such as (A B)*, has all their values in one node. The values are YYValue;
     * a symbol without a value has an empty one.
     */
    class YYNode
    {
    public:
        YYNode () = default;
        YYNode (int symbol, const char* name, int rule)
            : m_symbol (symbol)
            , m_name (name)
            , m_rule (rule)
        {
        }

        /** the number and the name that CookCC gave the part, such as "@1" */
        int symbol () const { return m_symbol; }
        std::string_view name () const { return m_name; }
        /** the production of the part that made the node, which tells alternatives apart */
        int rule () const { return m_rule; }

        std::size_t size () const { return m_values.size (); }
        bool empty () const { return m_values.empty (); }
        YYValue& operator[] (std::size_t i) { return m_values[i]; }
        const YYValue& operator[] (std::size_t i) const { return m_values[i]; }
        auto begin () { return m_values.begin (); }
        auto begin () const { return m_values.begin (); }
        auto end () { return m_values.end (); }
        auto end () const { return m_values.end (); }
        void add (YYValue&& value) { m_values.push_back (std::move (value)); }

    private:
        int m_symbol = 0;
        const char* m_name = "";
        int m_rule = 0;
        std::vector<YYValue> m_values;
    };

    /** A token of the capture list: int token and YYValue value. */
    struct YYCaptured;

    /** A symbol on a stack of the parser: int token and YYValue value, among others. */
    struct YYSymbol;

    /**
     * Parses the input.
     *
     * @return  what the action that ended the parse returned, 0 if the input was accepted
     *          without one, or 1 on a syntax error that was not recovered from.
     */
    int yyParse ()
    {
        if (_yyStateStack.empty ())
        {
            _yyStateStack.emplace_back (0, 0);
        }
        std::vector<YYCaptured> captured;
        for (;;)
        {
            if (_yyLookaheadStack.empty ())
            {
                yyValueRef ().template emplace<0> ();
                int token = self ().yyLex ();
                int column = yyColumn (token);
                if constexpr (yy_ignore)
                {
                    if (column == 3)
                    {
                        continue;
                    }
                }
                if constexpr (yy_capture)
                {
                    if (column == 4)
                    {
                        captured.push_back (YYCaptured{token, std::move (yyValueRef ())});
                        continue;
                    }
                }
                _yyLookaheadStack.emplace_back (token, 0, std::move (yyValueRef ()));
                _yyLookaheadStack.back ().serial = ++_yySerial;
                _yyLookaheadStack.back ().captured = std::move (captured);
                captured.clear ();
            }
            int column = yyColumn (_yyLookaheadStack.back ().token);
            int state = yyParserAction (_yyStateStack.back ().state, column);

            if (state > 0)
            {
                // shift
                _yyLookaheadStack.back ().state = state;
                _yyStateStack.push_back (std::move (_yyLookaheadStack.back ()));
                _yyLookaheadStack.pop_back ();
                continue;
            }
            if (state == 0)
            {
                if constexpr (!yy_recovery)
                {
                    return 1;
                }
                else
                {
                    if (!_yyInError)
                    {
                        if (self ().yyParseError (_yyLookaheadStack.back ().token))
                        {
                            return 1;
                        }
                        // the error token comes before the lookahead
                        _yyLookaheadStack.emplace_back (1, 0);
                        _yyLookaheadStack.back ().serial = ++_yySerial;
                        _yyInError = true;
                    }
                    else if (column == 1)
                    {
                        // look for a state that takes the error token
                        if (_yyStateStack.size () <= 1)
                        {
                            return 1;
                        }
                        _yyStateStack.pop_back ();
                    }
                    else
                    {
                        // skip the lookahead, unless it is the end of the input
                        if (column == 0)
                        {
                            return 1;
                        }
                        _yyLookaheadStack.pop_back ();
                    }
                    continue;
                }
            }

            // reduce
            _yyInError = false;
            int rule = -state;
            _yyArgStart = _yyStateStack.size () - yy_parser_rules[rule] - 1;
            if (rule == 1)
            {
                return 0;
            }
            state = yyParserGoto (_yyStateStack[_yyArgStart].state, rule);
            yyValueRef ().template emplace<0> ();
            int result = 0;
            if (yyReduce (rule, result))
            {
                return result;
            }
            while (_yyStateStack.size () > _yyArgStart + 1)
            {
                _yyStateStack.pop_back ();
            }
            _yyStateStack.emplace_back (-rule, state, std::move (yyValueRef ()));
        }
    }

    /**
     * The tokens of the capture list that came before a symbol, which must be a token.
     *
     * @param   arg     the position of the symbol in the rule, from 1.
     */
    const std::vector<YYCaptured>& getCapturedTerminals (int arg) const
    {
        return _yyStateStack[_yyArgStart + static_cast<std::size_t> (arg)].captured;
    }

    /**
     * The name of a token or a nonterminal as the grammar writes it.
     */
    static std::string getSymbolName (int symbol)
    {
        if (symbol == 0)
        {
            return "$";
        }
        if (symbol == 1)
        {
            return "error";
        }
        if (symbol >= 256 && symbol < 256 + static_cast<int> (std::size (yy_symbolNames)))
        {
            return yy_symbolNames[symbol - 256];
        }
        switch (symbol)
        {
            case '\n':
                return "'\\n'";
            case '\r':
                return "'\\r'";
            case '\t':
                return "'\\t'";
            case '\\':
                return "'\\\\'";
            default:
                break;
        }
        if (symbol < 0 || symbol > 255)
        {
            return "Unknown symbol: " + std::to_string (symbol);
        }
        if (symbol < 32 || symbol >= 127)
        {
            char hex[8];
            std::snprintf (hex, sizeof (hex), "'\\x%x'", static_cast<unsigned> (symbol));
            return hex;
        }
        return std::string ("'") + static_cast<char> (symbol) + "'";
    }

    /**
     * The name of a token for error messages: its [[cookcc::token_name]], or getSymbolName ().
     * Define this function in the grammar class to show other names.
     */
    std::string yyGetTokenName (int token)
    {
        if (token == 0)
        {
            return "end of input";
        }
        const char* name = yyReadableName (token);
        return name ? std::string (name) : getSymbolName (token);
    }

    /**
     * Called on a syntax error. This one prints yyGetErrorMessage () to stderr; define this
     * function in the grammar class to report errors in another way, or throw an exception.
     *
     * @param   token   the token that caused the error.
     * @return  true to end the parse, false to recover with the rules that have the error token.
     */
    bool yyParseError (int token)
    {
        // after a rule such as "stmt : error", the same token can be an error again
        if (_yyErrorSerial != yyPeekLookahead ().serial)
        {
            _yyErrorSerial = yyPeekLookahead ().serial;
            std::fprintf (stderr, "%s\n", self ().yyGetErrorMessage (token).c_str ());
        }
        return isUnhandledTerminal (token);
    }

    /**
     * A message for a syntax error, such as "syntax error: unexpected ')', expecting NUMBER or
     * '('". The expected tokens are left out if there are more than five. For yyParseError ().
     */
    std::string yyGetErrorMessage (int token)
    {
        std::string message = "syntax error: unexpected ";
        message += token < 0 || token > yy_maxTerminal ? "token " + std::to_string (token)
                                                       : self ().yyGetTokenName (token);
        std::vector<int> tokens = yyGetExpectedTokens ();
        // the end of the input goes last
        if (!tokens.empty () && tokens[0] == 0)
        {
            std::rotate (tokens.begin (), tokens.begin () + 1, tokens.end ());
        }
        // a name that several tokens share is listed once
        std::vector<std::string> names;
        for (int t : tokens)
        {
            std::string name = self ().yyGetTokenName (t);
            if (std::find (names.begin (), names.end (), name) == names.end ())
            {
                names.push_back (std::move (name));
            }
        }
        if (names.size () <= 5)
        {
            for (std::size_t i = 0; i < names.size (); ++i)
            {
                message += i == 0 ? ", expecting " : i == names.size () - 1 ? " or " : ", ";
                message += names[i];
            }
        }
        return message;
    }

    /**
     * The tokens that the parser can continue with, in ascending order; 0 is the end of the
     * input. For yyParseError ().
     */
    std::vector<int> yyGetExpectedTokens () const
    {
        std::vector<int> tokens;
        if (_yyStateStack.empty ())
        {
            return tokens;
        }
        for (int i = 0; i <= yy_maxTerminal; ++i)
        {
            int column = yy_parser_ecs[i];
            // not the error token, nor tokens that no rule uses
            if (column == 1 || column == 2 || (yy_ignore && column == 3) ||
                (yy_capture && column == 4))
            {
                continue;
            }
            if (yyIsExpected (column))
            {
                tokens.push_back (i);
            }
        }
        return tokens;
    }

    /** Whether no rule uses the token. */
    static bool isUnhandledTerminal (int token) { return yyColumn (token) == 2; }

    /**
     * The next token. For the actions of rules with the error token. Throws std::logic_error if
     * yyPopLookahead () dropped it.
     */
    YYSymbol& yyPeekLookahead ()
    {
        if (_yyLookaheadStack.empty ())
        {
            throw std::logic_error ("yyPeekLookahead () without a lookahead token");
        }
        return _yyLookaheadStack.back ();
    }

    /**
     * Drops the next token. For the actions of rules with the error token. Throws
     * std::logic_error if it was dropped already.
     */
    void yyPopLookahead ()
    {
        if (_yyLookaheadStack.empty ())
        {
            throw std::logic_error ("yyPopLookahead () without a lookahead token");
        }
        _yyLookaheadStack.pop_back ();
    }

    /** Ends the recovery from an error, so that the next error is reported. */
    void yyClearError () { _yyInError = false; }

private:
    // the column of a token in the parser tables; 2 for a token that no rule uses
    static int yyColumn (int token)
    {
        return token >= 0 && token <= yy_maxTerminal ? yy_parser_ecs[token] : 2;
    }

    // whether the parser can shift a token, or accept: goes through the reductions on a copy of
    // the states
    bool yyIsExpected (int column) const
    {
        std::vector<int> states;
        for (const YYSymbol& symbol : _yyStateStack)
        {
            states.push_back (symbol.state);
        }
        // the limit is for ambiguous grammars that can reduce forever
        for (std::size_t steps = states.size () + 10000; steps > 0; --steps)
        {
            int state = yyParserAction (states.back (), column);
            if (state >= 0)
            {
                return state > 0;
            }
            int rule = -state;
            if (rule == 1)
            {
                return column == 0;
            }
            states.resize (states.size () - yy_parser_rules[rule]);
            states.push_back (yyParserGoto (states.back (), rule));
        }
        return false;
    }

    YYValue& yyArgValue (int arg)
    {
        return _yyStateStack[_yyArgStart + static_cast<std::size_t> (arg)].value;
    }

    // the value of a symbol of the rule, which is alternative I of YYValue
    template <std::size_t I>
    auto& yyArg (int arg)
    {
        auto* value = std::get_if<I> (&yyArgValue (arg));
        if (!value)
        {
            throw std::logic_error (
                "the value of " +
                getSymbolName (_yyStateStack[_yyArgStart + static_cast<std::size_t> (arg)].token) +
                " does not have the type that its lex action gives it");
        }
        return *value;
    }

    // a node of the first count symbols of the rule
    template <std::size_t I>
    void yyMakeNode (int symbol, const char* name, int rule, int count)
    {
        YYNode node (symbol, name, rule);
        for (int i = 1; i <= count; ++i)
        {
            node.add (std::move (yyArgValue (i)));
        }
        yyValueRef ().template emplace<I> (std::move (node));
    }

    // the node of the first symbol, with the other ones added
    template <std::size_t I>
    void yyAppendNode (int count)
    {
        YYNode node (std::move (yyArg<I> (1)));
        for (int i = 2; i <= count; ++i)
        {
            node.add (std::move (yyArgValue (i)));
        }
        yyValueRef ().template emplace<I> (std::move (node));
    }

    void yyResetParser ()
    {
        _yyLookaheadStack.clear ();
        _yyStateStack.clear ();
        _yyArgStart = 0;
        _yyInError = false;
        yyValueRef ().template emplace<0> ();
    }

    std::vector<YYSymbol> _yyLookaheadStack;
    std::vector<YYSymbol> _yyStateStack;
    // the place in the state stack before the first symbol of the rule
    std::size_t _yyArgStart = 0;
    bool _yyInError = false;
    // numbers the tokens, to know the one that the last error message was for
    unsigned long _yySerial = 0;
    unsigned long _yyErrorSerial = 0;
)cookcc";

    const char* const PARSER_TYPES = R"cookcc(
template <class Derived>
struct BASE<Derived>::YYCaptured
{
    int token;
    YYValue value;
};

template <class Derived>
struct BASE<Derived>::YYSymbol
{
    YYSymbol (int t, int s) : token (t), state (s) {}
    YYSymbol (int t, int s, YYValue&& v) : token (t), state (s), value (std::move (v)) {}
    YYSymbol (YYSymbol&&) = default;
    YYSymbol& operator= (YYSymbol&&) = default;

    // negative for a nonterminal: the rule that made it
    int token;
    int state;
    unsigned long serial = 0;
    YYValue value;
    std::vector<YYCaptured> captured;
};
)cookcc";
}
