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
    /**
     * The kinds of Clang's tokens.
     *
     * @author  Heng Yuan
     */
    enum class TokenKind
    {
        Punctuation,
        Keyword,
        Identifier,
        Literal,
        Comment
    };

    /**
     * A token of the source file.
     *
     * @author  Heng Yuan
     */
    struct Token
    {
        TokenKind kind;
        std::string text;
        SourcePos pos;
    };

    /**
     * An argument value as written.
     *
     * @author  Heng Yuan
     */
    struct Value
    {
        /**
         * How the value is written.
         */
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

    /**
     * An argument of a tag.
     *
     * @author  Heng Yuan
     */
    struct Argument
    {
        /** empty for a positional argument */
        std::string name;
        SourcePos namePos;
        Value value;
    };

    /**
     * One attribute in the cookcc namespace.
     *
     * @author  Heng Yuan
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
     * Finds the end of an attribute group: "[[", and the matching "]]". Brackets, parentheses and
     * braces inside are balanced.
     *
     * @param   tokens
     *          the tokens of the file.
     * @param   i
     *          the index of the first token of the group.
     * @return  the index just past the "]]", or 0 if tokens[i] and tokens[i + 1] are not "[[".
     */
    std::size_t attributeGroupEnd (const std::vector<Token>& tokens, std::size_t i);

    /**
     * Parses the attribute group tokens[begin, end), which starts with "[[" and ends with "]]".
     * Attributes outside the cookcc namespace are skipped. Syntax errors go to diags.
     *
     * @param   tokens
     *          the tokens of the file.
     * @param   begin
     *          the index of the first token of the group.
     * @param   end
     *          the index just past its last token.
     * @param   diags
     *          receives the syntax errors.
     * @return  the tags in the cookcc namespace.
     */
    std::vector<Tag> parseAttributeGroup (const std::vector<Token>& tokens, std::size_t begin,
                                          std::size_t end, Diagnostics& diags);

    /**
     * Decodes one C++ string literal (ordinary, u8 or raw) as the compiler would.
     *
     * @param   spelling
     *          the literal as written.
     * @param   out
     *          receives the string.
     * @param   offsets
     *          if not null, receives for each byte of out the offset in spelling where its
     *          character or escape sequence starts, followed by the offset of the closing quote (of
     *          ")delim\"" for a raw string).
     * @return  an empty string on success, otherwise the error.
     */
    std::string decodeStringLiteral (std::string_view spelling, std::string& out,
                                     std::vector<std::size_t>* offsets = nullptr);

    /**
     * Finds where a byte of a string value's text was written in the source. Raw strings may span
     * lines.
     *
     * @param   value
     *          the string value.
     * @param   offset
     *          the offset of the byte in the text.
     * @return  the start of the character or escape sequence that gave the byte, or the closing
     *          quote of the last piece for an offset at the end of the text.
     */
    SourcePos positionInString (const model::StringValue& value, std::size_t offset);
}
