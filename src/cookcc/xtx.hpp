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
#ifndef COOKCC_COOKCC_XTX_HPP
#define COOKCC_COOKCC_XTX_HPP

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

/**
 * The tables CookCC writes with -lang xtx (XTX version 1; CookCC's docs/output/xtx.rst and
 * xtx.dtd describe the format).
 */
namespace cookcc::xtx
{
    /** the newest XTX version this tool reads */
    constexpr int VERSION = 1;

    /**
     * A message of CookCC.
     *
     * @author  Heng Yuan
     */
    struct Message
    {
        bool error = false;
        /** input, lexer, parser, grammar or internal */
        std::string section;
        std::string type;
        std::string id;
        /** offset in the pattern, or -1 */
        long offset = -1;
        /** place in the .xcc file, 0 if not known */
        unsigned line = 0;
        unsigned column = 0;
        std::string text;
    };

    /**
     * A token, as CookCC numbers it.
     *
     * @author  Heng Yuan
     */
    struct Token
    {
        std::string name;
        long value = 0;
        std::string readable;
        std::string id;
    };

    /**
     * An array of a lexer or parser table.
     *
     * @author  Heng Yuan
     */
    struct Array
    {
        std::string name;
        long min = 0;
        long max = 0;
        /** 0 for a one-dimensional array */
        long rows = 0;
        long columns = 0;
        std::vector<long> values;
    };

    /**
     * A lexer state, and where its DFA begins.
     *
     * @author  Heng Yuan
     */
    struct State
    {
        std::string name;
        long begin = 0;
    };

    /**
     * A step of a place in the match: forward to the first character in chars, then skip more.
     *
     * @author  Heng Yuan
     */
    struct Scan
    {
        /** pairs of first and last character */
        std::vector<long> chars;
        long skip = 0;
        bool wholeChars = false;
    };

    /**
     * A place in the match: offset characters from its start or end, then the scans.
     *
     * @author  Heng Yuan
     */
    struct Position
    {
        long offset = 0;
        bool fromEnd = false;
        bool wholeChars = false;
        std::vector<Scan> scans;
    };

    /**
     * A named group of a pattern.
     *
     * @author  Heng Yuan
     */
    struct Group
    {
        std::string name;
        Position start;
        Position end;
    };

    /**
     * The trailing context of a pattern r/s, where r or s has a fixed length.
     *
     * @author  Heng Yuan
     */
    struct Trail
    {
        bool fromEnd = false;
        long length = 0;
        bool wholeChars = false;
    };

    /**
     * The trailing context of a pattern r/s, where neither has a fixed length: two DFAs that find
     * the split.
     *
     * @author  Heng Yuan
     */
    struct TrailSplit
    {
        std::vector<long> head;
        std::vector<long> tail;
    };

    /**
     * What the lexer does when a pattern matches.
     *
     * @author  Heng Yuan
     */
    struct Case
    {
        long value = 0;
        std::string id;
        /** empty, default, surrogate, malformed or eof */
        std::string internal;
        bool newline = false;
        std::optional<Trail> trail;
        std::optional<TrailSplit> trailSplit;
        std::vector<Group> groups;
    };

    /**
     * The lexer: its options, states, cases and tables.
     *
     * @author  Heng Yuan
     */
    struct Lexer
    {
        std::string table;
        bool unicode = false;
        /** the patterns match characters, and the tables read their UTF-8 bytes */
        bool utf8 = false;
        bool eob = false;
        bool backup = false;
        bool bol = false;
        bool bolStates = false;
        bool lineMode = false;
        bool yywrap = false;
        bool position = false;
        std::map<std::string, long> stats;
        std::vector<State> states;
        std::vector<Case> cases;
        std::vector<Array> arrays;

        /**
         * Finds an array.
         *
         * @param   name
         *          the name of the array.
         * @return  the array, or null if there is none.
         */
        const Array* array (std::string_view name) const;
    };

    /**
     * A symbol of the grammar.
     *
     * @author  Heng Yuan
     */
    struct Symbol
    {
        long value = 0;
        std::string name;
    };

    /**
     * A production of the grammar.
     *
     * @author  Heng Yuan
     */
    struct Rule
    {
        long value = 0;
        std::string id;
        /** empty, or ?, *, + or | for a production CookCC adds */
        std::string internal;
        std::string lhs;
        long symbol = 0;
        std::vector<long> symbols;
        std::string terms;
        std::string translated;
    };

    /**
     * The parser: its options, symbols, rules and tables.
     *
     * @author  Heng Yuan
     */
    struct Parser
    {
        std::string table;
        bool recovery = false;
        bool parseError = false;
        bool ignore = false;
        bool capture = false;
        /** -1 if not given */
        long baseAdd = -1;
        std::map<std::string, long> stats;
        std::vector<Symbol> symbols;
        std::vector<Rule> rules;
        std::vector<Array> arrays;

        /**
         * Finds an array.
         *
         * @param   name
         *          the name of the array.
         * @return  the array, or null if there is none.
         */
        const Array* array (std::string_view name) const;
    };

    /**
     * All that CookCC wrote about a grammar.
     *
     * @author  Heng Yuan
     */
    struct Document
    {
        int version = 0;
        std::string generator;
        std::vector<Message> messages;
        std::vector<Token> tokens;
        std::optional<Lexer> lexer;
        std::optional<Parser> parser;
    };

    /**
     * Reads an XTX document, and checks its version, that each array has size values between min
     * and max, and that compressed parser tables have a row of gotos for each nonterminal.
     *
     * @param   text
     *          the document.
     * @param   doc
     *          receives what it says.
     * @return  an empty string on success, otherwise the error.
     */
    std::string read (std::string_view text, Document& doc);
}

#endif
