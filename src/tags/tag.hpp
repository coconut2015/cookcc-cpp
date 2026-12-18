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
#include "model/grammar.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

// [[cookcc::...]] tags read from Clang's tokens. Nothing here uses libclang, so the parser can be
// tested on hand-made tokens.
namespace cookcc::tags
{
    enum class TokenKind
    {
        Punctuation,
        Keyword,
        Identifier,
        Literal,
        Comment
    };

    struct Token
    {
        TokenKind kind;
        std::string text;
        SourcePos pos;
    };

    /**
     * An argument value as written.
     */
    struct Value
    {
        enum class Kind
        {
            /** one or more adjacent string literals */
            String,
            /** an identifier, a qualified name (a::b), $, true or false */
            Identifier,
            /** a decimal integer */
            Integer,
            /** a character literal, kept as written */
            Char,
            /** values in parentheses: (1, 3) */
            List
        };

        Kind kind = Kind::Identifier;
        SourcePos pos;
        /** the decoded string, the identifier, the digits or the character literal */
        std::string text;
        long long integer = 0;
        std::vector<model::StringPiece> pieces;
        std::vector<Value> items;
    };

    struct Argument
    {
        /** empty for a positional argument */
        std::string name;
        SourcePos namePos;
        Value value;
    };

    /**
     * One attribute in the cookcc namespace.
     */
    struct Tag
    {
        std::string name;
        /** the tag name, for messages about the tag */
        SourcePos pos;
        /** the "cookcc" token, where Clang reports the unknown attribute */
        SourcePos scopePos;
        bool hasParens = false;
        std::vector<Argument> args;
        /** an argument had a syntax error, already reported: the tag is not used */
        bool bad = false;
    };

    /**
     * If tokens[i] and tokens[i + 1] are "[[", the index just past the matching "]]"; otherwise
     * 0. Brackets, parentheses and braces inside are balanced.
     */
    std::size_t attributeGroupEnd (const std::vector<Token>& tokens, std::size_t i);

    /**
     * Parses the attribute group tokens[begin, end), which starts with "[[" and ends with "]]".
     * Attributes outside the cookcc namespace are skipped. Syntax errors go to diags.
     */
    std::vector<Tag> parseAttributeGroup (const std::vector<Token>& tokens, std::size_t begin,
                                          std::size_t end, Diagnostics& diags);

    /**
     * Decodes one C++ string literal (ordinary, u8 or raw) as the compiler would. With offsets,
     * also gives for each byte of out the offset in spelling where its character or escape
     * sequence starts, followed by the offset of the closing quote (of ")delim\"" for a raw
     * string).
     *
     * @return  an empty string on success, otherwise the error.
     */
    std::string decodeStringLiteral (std::string_view spelling, std::string& out,
                                     std::vector<std::size_t>* offsets = nullptr);

    /**
     * Where the byte at offset in a string value's text was written in the source: the start of
     * the character or escape sequence that gave it. An offset at the end of the text is the
     * closing quote of the last piece. Raw strings may span lines.
     */
    SourcePos positionInString (const model::StringValue& value, std::size_t offset);
}
