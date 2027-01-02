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
#pragma once

#include "model/diagnostics.hpp"

#include <cstddef>
#include <string>
#include <vector>

// The grammar model: what the tags of one grammar class say, independent of how they were
// spelled. Like CookCC's Document, but it also keeps the C++ side (methods and their types) and
// the source position of everything, for error messages.
namespace cookcc::model
{
    /**
     * One string literal of a string value, as written. A value can be several adjacent
     * literals; M3 maps CookCC's pattern offsets back to a column through these.
     *
     * @author  Heng Yuan
     */
    struct StringPiece
    {
        SourcePos pos;
        std::string spelling;
    };

    /**
     * A string from a tag, decoded the way the compiler decodes it.
     *
     * @author  Heng Yuan
     */
    struct StringValue
    {
        std::string text;
        SourcePos pos;
        std::vector<StringPiece> pieces;
    };

    /**
     * The associativity of a precedence level.
     *
     * @author  Heng Yuan
     */
    enum class Assoc
    {
        /** tokens before the first precedence tag: no precedence */
        None,
        Left,
        Right,
        Nonassoc,
        /** like Nonassoc, but no precedence if it is the first level */
        Group
    };

    /**
     * An enumerator of the token enum.
     *
     * @author  Heng Yuan
     */
    struct Token
    {
        std::string name;
        long long value = 0;
        SourcePos pos;
        /** the name for syntax error messages, from token_name; empty if not given */
        std::string readable;
    };

    /**
     * Tokens of one precedence level, or the tokens before the first level.
     *
     * @author  Heng Yuan
     */
    struct TokenGroup
    {
        Assoc assoc = Assoc::None;
        SourcePos pos;
        std::vector<Token> tokens;
    };

    /**
     * The type of a parameter or of a result.
     *
     * @author  Heng Yuan
     */
    struct Type
    {
        /**
         * What the generated code does with the type.
         */
        enum class Kind
        {
            Void,
            Int,
            /** the grammar's token enum */
            TokenEnum,
            /** ASTNode: the values of a group, or of a list */
            Node,
            /** ASTListNode: the values of a list */
            ListNode,
            /** the generated YYValue: any value */
            AnyValue,
            Other
        };

        /**
         * The kind of reference.
         */
        enum class Ref
        {
            None,
            LValue,
            RValue
        };

        Kind kind = Kind::Other;
        /** fully qualified, without const and references: the spelling for generated code */
        std::string spelling;
        /** canonical type without const and references: two types are the same if these are */
        std::string canonical;
        bool isConst = false;
        Ref ref = Ref::None;
    };

    /**
     * A parameter of an action.
     *
     * @author  Heng Yuan
     */
    struct Param
    {
        std::string name;
        Type type;
        SourcePos pos;
    };

    /**
     * A member function with a lex or rule tag.
     *
     * @author  Heng Yuan
     */
    struct Method
    {
        std::string name;
        SourcePos pos;
        Type result;
        std::vector<Param> params;
        bool isStatic = false;
    };

    /**
     * A token named in a tag: token = or precedence =.
     *
     * @author  Heng Yuan
     */
    struct TokenRef
    {
        /**
         * What the tag names.
         */
        enum class Kind
        {
            None,
            /** an enumerator of the token enum */
            Name,
            /** $, the end of input */
            Eof,
            /** the error token */
            Error,
            /** a character literal such as '+', spelled as written */
            Char
        };

        Kind kind = Kind::None;
        std::string text;
        SourcePos pos;
    };

    /**
     * What the generated lexer does with a lex action's result (as the Java front end).
     *
     * @author  Heng Yuan
     */
    enum class LexAction
    {
        /** void, no token =: keep lexing */
        Continue,
        /** returns int or the token enum, no token =: the result is the token */
        ReturnToken,
        /** void with token =: return the token, no value */
        Token,
        /** another type with token =: return the token, the result is its value */
        TokenWithValue
    };

    /**
     * A lex tag.
     *
     * @author  Heng Yuan
     */
    struct Lex
    {
        /** index in Grammar::lexes; the .xcc id is "l" followed by it */
        unsigned id = 0;
        /** index in Grammar::methods */
        std::size_t method = 0;
        /** the tag's name */
        SourcePos pos;
        StringValue pattern;
        std::vector<std::string> states;
        bool nocase = false;
        TokenRef token;
        LexAction action = LexAction::Continue;
    };

    /**
     * What the generated parser does with a rule action's result. In the Java front end an int
     * always ends the parse, and an Integer is a value; C++ has only int, so the tag tells.
     *
     * @author  Heng Yuan
     */
    enum class RuleAction
    {
        /** void: the LHS has no value */
        NoValue,
        /** int with value = false: yyParse () ends, and returns the result */
        EndParse,
        /** another type, or int without value = false: the result is the LHS's value */
        Value
    };

    /**
     * A rule tag.
     *
     * @author  Heng Yuan
     */
    struct Rule
    {
        /** index in Grammar::rules; the .xcc id is "r" followed by it */
        unsigned id = 0;
        std::size_t method = 0;
        SourcePos pos;
        std::string lhs;
        SourcePos lhsPos;
        StringValue rhs;
        /** 1-based positions in the RHS, one per parameter */
        std::vector<int> args;
        TokenRef precedence;
        RuleAction action = RuleAction::NoValue;
    };

    /**
     * A shortcut tag: a name for a part of a pattern.
     *
     * @author  Heng Yuan
     */
    struct Shortcut
    {
        std::string name;
        SourcePos pos;
        StringValue pattern;
    };

    /**
     * An ignore tag: the tokens that the parser skips, and the ones of them it keeps.
     *
     * @author  Heng Yuan
     */
    struct Ignore
    {
        SourcePos pos;
        std::vector<std::string> list;
        std::vector<std::string> capture;
    };

    /**
     * The option tag of the class.
     *
     * @author  Heng Yuan
     */
    struct Options
    {
        SourcePos pos;
        std::string lexerTable = "compressed";
        std::string parserTable = "compressed";
        bool lineMode = false;
        /** track the beginning of a line even when no pattern uses ^ */
        bool bol = false;
        bool warnBackup = false;
        /** a faster lexer for long tokens, with a little more code */
        bool longTokens = true;
        /** call yyWrap () at the end of each input */
        bool yywrap = false;
        /** keep the position of each token and symbol */
        bool position = false;
        /** match characters in UTF-8 text, and not bytes */
        bool utf8 = false;
        /** false: a syntax error ends the parse */
        bool recovery = true;
        /** the name of the generated base class; empty if not given */
        std::string base;
        /** the generated header, relative to the file of the class; empty if not given */
        StringValue output;
        /** the start symbol; empty means the LHS of the first rule */
        std::string start;
    };

    /**
     * All that the tags of a grammar class say.
     *
     * @author  Heng Yuan
     */
    struct Grammar
    {
        /** the class name as written, and with its namespaces and enclosing classes */
        std::string className;
        std::string qualifiedName;
        SourcePos pos;
        /**
         * Where the declaration that holds the class starts: the class itself, or its outermost
         * enclosing namespace, extern block or class. An #include goes above it.
         */
        SourcePos topLevelPos;
        Options options;

        /** the token enum; empty if the class has none */
        std::string tokenEnum;
        bool tokenEnumScoped = false;
        SourcePos tokenEnumPos;
        std::vector<TokenGroup> tokenGroups;

        std::vector<Shortcut> shortcuts;
        std::vector<Method> methods;
        std::vector<Lex> lexes;
        std::vector<Rule> rules;
        std::vector<Ignore> ignores;

        /**
         * Finds a token.
         *
         * @param   name
         *          the name of the token.
         * @return  the token, or null if there is none.
         */
        const Token* findToken (const std::string& name) const;
    };

    /**
     * Writes the model as text, for tests and for --dump-model.
     *
     * @param   grammar
     *          the model.
     * @return  the text.
     */
    std::string dump (const Grammar& grammar);
}
