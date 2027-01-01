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
#include "tags/args.hpp"
#include "tags/tag.hpp"

#include <doctest.h>

#include <cctype>
#include <string>
#include <vector>

using namespace cookcc;
using namespace cookcc::tags;

namespace
{
    // A small tokenizer for the tests, enough for attribute groups: names, numbers, string and
    // character literals (raw strings without ')' inside), and punctuation.
    std::vector<Token>
    lex (const std::string& s)
    {
        std::vector<Token> tokens;
        unsigned column = 1;
        for (std::size_t i = 0; i < s.size ();)
        {
            char c = s[i];
            std::size_t start = i;
            TokenKind kind = TokenKind::Punctuation;
            if (c == ' ')
            {
                ++i;
                ++column;
                continue;
            }
            if (c == '/' && i + 1 < s.size () && s[i + 1] == '*')
            {
                i = s.find ("*/", i) + 2;
                kind = TokenKind::Comment;
            }
            else if (c == 'R' && i + 1 < s.size () && s[i + 1] == '"')
            {
                i = s.find (")\"", i) + 2;
                kind = TokenKind::Literal;
            }
            else if (c == '"' || c == '\'' ||
                     ((c == 'L' || c == 'u') && i + 1 < s.size () && s[i + 1] == '"'))
            {
                char quote = c == '\'' ? '\'' : '"';
                i = s.find (quote, i) + 1;
                while (i < s.size () && s[i] != quote)
                {
                    i += s[i] == '\\' ? 2 : 1;
                }
                ++i;
                kind = TokenKind::Literal;
            }
            else if (std::isalpha ((unsigned char)c) || c == '_' || c == '$')
            {
                while (i < s.size () &&
                       (std::isalnum ((unsigned char)s[i]) || s[i] == '_' || s[i] == '$'))
                {
                    ++i;
                }
                std::string word = s.substr (start, i - start);
                kind = (word == "true" || word == "false" || word == "using")
                           ? TokenKind::Keyword
                           : TokenKind::Identifier;
            }
            else if (std::isdigit ((unsigned char)c))
            {
                while (i < s.size () && std::isalnum ((unsigned char)s[i]))
                {
                    ++i;
                }
                kind = TokenKind::Literal;
            }
            else if (s.compare (i, 2, "::") == 0)
            {
                i += 2;
            }
            else if (s.compare (i, 3, "...") == 0)
            {
                i += 3;
            }
            else
            {
                ++i;
            }
            Token t;
            t.kind = kind;
            t.text = s.substr (start, i - start);
            t.pos.file = "t.hpp";
            t.pos.line = 1;
            t.pos.column = column;
            t.pos.offset = (unsigned)start;
            column += (unsigned)(i - start);
            tokens.push_back (std::move (t));
        }
        return tokens;
    }

    std::vector<Tag>
    parse (const std::string& s, Diagnostics& diags)
    {
        std::vector<Token> tokens = lex (s);
        std::size_t end = attributeGroupEnd (tokens, 0);
        REQUIRE (end == tokens.size ());
        return parseAttributeGroup (tokens, 0, end, diags);
    }

    std::string
    firstError (const Diagnostics& diags)
    {
        return diags.all ().empty () ? "" : diags.all ()[0].message;
    }

    std::string
    decode (const std::string& literal)
    {
        std::string out;
        std::string error = decodeStringLiteral (literal, out);
        return error.empty () ? out : "ERROR: " + error;
    }
}

TEST_CASE ("decodeStringLiteral")
{
    CHECK (decode ("\"abc\"") == "abc");
    CHECK (decode ("\"[ \\t]\"") == "[ \t]");
    CHECK (decode ("\"[ \\\\t]\"") == "[ \\t]");
    CHECK (decode ("\"\\\"q\\\"\"") == "\"q\"");
    CHECK (decode ("\"\\x41\\101\\0\"") == std::string ("AA\0", 3));
    CHECK (decode ("\"\\u00e9\\U0001F600\"") == "\xc3\xa9\xf0\x9f\x98\x80");
    CHECK (decode ("u8\"x\"") == "x");
    CHECK (decode ("R\"([0-9]+\\t)\"") == "[0-9]+\\t");
    CHECK (decode ("R\"xy(a)\"b)xy\"") == "a)\"b");
    CHECK (decode ("u8R\"(r)\"") == "r");
    // a line end is \n, as for the compiler, also in a file with \r\n
    CHECK (decode ("R\"(a\r\nb)\"") == "a\nb");
    CHECK (decode ("R\"(\r\n\r\n)\"") == "\n\n");
    CHECK (decode ("R\"(a\rb)\"") == "a\rb");
    CHECK (decode ("\"\"") == "");
    // errors
    CHECK (decode ("L\"x\"") == "ERROR: only ordinary and u8 string literals can be used");
    CHECK (decode ("u\"x\"") == "ERROR: only ordinary and u8 string literals can be used");
    CHECK (decode ("\"\\q\"") == "ERROR: unknown escape sequence '\\q'");
    CHECK (decode ("\"\\x\"") == "ERROR: bad \\x escape sequence");
    CHECK (decode ("\"\\x100\"") == "ERROR: bad \\x escape sequence");
    CHECK (decode ("\"\\777\"") == "ERROR: bad octal escape sequence");
    CHECK (decode ("\"\\u12\"") == "ERROR: bad universal character name");
    CHECK (decode ("\"\\ud800\"") == "ERROR: bad universal character name");
    CHECK (decode ("\"x\"_s") == "ERROR: a string literal cannot have a suffix");
    CHECK (decode ("R\"(x)\"_s") == "ERROR: a string literal cannot have a suffix");
    CHECK (decode ("R\"x") == "ERROR: malformed raw string literal");
    CHECK (decode ("x") == "ERROR: malformed string literal");
}

TEST_CASE ("parseAttributeGroup: arguments")
{
    Diagnostics diags;
    std::vector<Tag> tags = parse (
        "[[cookcc::lex (R\"([0-9]+)\", token = Token::INTEGER, state = \"A B\", nocase = true)]]",
        diags);
    CHECK (!diags.hasErrors ());
    REQUIRE (tags.size () == 1);
    const Tag& t = tags[0];
    CHECK (t.name == "lex");
    CHECK (t.pos.column == 11);
    CHECK (t.scopePos.column == 3);
    CHECK (t.hasParens);
    CHECK (!t.bad);
    REQUIRE (t.args.size () == 4);
    CHECK (t.args[0].name.empty ());
    CHECK (t.args[0].value.kind == Value::Kind::String);
    CHECK (t.args[0].value.text == "[0-9]+");
    REQUIRE (t.args[0].value.pieces.size () == 1);
    CHECK (t.args[0].value.pieces[0].spelling == "R\"([0-9]+)\"");
    CHECK (t.args[1].name == "token");
    CHECK (t.args[1].value.kind == Value::Kind::Identifier);
    CHECK (t.args[1].value.text == "Token::INTEGER");
    CHECK (t.args[2].value.text == "A B");
    CHECK (t.args[3].value.kind == Value::Kind::Identifier);
    CHECK (t.args[3].value.text == "true");
}

TEST_CASE ("parseAttributeGroup: lists, numbers, $, characters, adjacent strings")
{
    Diagnostics diags;
    std::vector<Tag> tags =
        parse ("[[cookcc::rule (expr, \"'-' \" \"expr\", args = (2), precedence = '-'), "
               "cookcc::lex (\"x\", token = $), cookcc::rule (s, \"A B\", args = 2)]]",
               diags);
    CHECK (!diags.hasErrors ());
    REQUIRE (tags.size () == 3);
    CHECK (tags[0].args[1].value.text == "'-' expr");
    CHECK (tags[0].args[1].value.pieces.size () == 2);
    CHECK (tags[0].args[2].value.kind == Value::Kind::List);
    REQUIRE (tags[0].args[2].value.items.size () == 1);
    CHECK (tags[0].args[2].value.items[0].integer == 2);
    CHECK (tags[0].args[3].value.kind == Value::Kind::Char);
    CHECK (tags[0].args[3].value.text == "'-'");
    CHECK (tags[1].args[1].value.text == "$");
    CHECK (tags[2].args[2].value.kind == Value::Kind::Integer);
    CHECK (tags[2].args[2].value.integer == 2);
}

TEST_CASE ("parseAttributeGroup: other attributes, using prefix, no arguments")
{
    Diagnostics diags;
    std::vector<Tag> tags =
        parse ("[[nodiscard, gnu::cold, cookcc::tokens, deprecated (\"x\")]]", diags);
    CHECK (!diags.hasErrors ());
    REQUIRE (tags.size () == 1);
    CHECK (tags[0].name == "tokens");
    CHECK (!tags[0].hasParens);

    tags = parse ("[[using cookcc: lex (\"a\"), left]]", diags);
    CHECK (!diags.hasErrors ());
    REQUIRE (tags.size () == 2);
    CHECK (tags[0].name == "lex");
    CHECK (tags[1].name == "left");
    // the scope of both is the cookcc after using
    CHECK (tags[0].scopePos.column == 9);
    CHECK (tags[1].scopePos.column == 9);

    tags = parse ("[[using gnu: cold]]", diags);
    CHECK (tags.empty ());

    tags = parse ("[[cookcc::lex /* why */ (\"a\")]]", diags);
    CHECK (!diags.hasErrors ());
    REQUIRE (tags.size () == 1);
    CHECK (tags[0].args.size () == 1);

    tags = parse ("[[cookcc::rule (s, \"\", args = ())]]", diags);
    CHECK (!diags.hasErrors ());
    CHECK (tags[0].args[2].value.items.empty ());
}

TEST_CASE ("parseAttributeGroup: errors")
{
    struct Case
    {
        const char* group;
        const char* error;
    };
    const Case cases[] = {
        {"[[cookcc::lex (\"a\",)]]", "empty argument"},
        {"[[cookcc::lex (,\"a\")]]", "empty argument"},
        {"[[cookcc::lex (token =)]]", "missing value after 'token ='"},
        {"[[cookcc::lex (\"a\" b)]]", "unexpected 'b' after the value"},
        {"[[cookcc::lex (+)]]", "unexpected '+' in the argument"},
        {"[[cookcc::rule (s, \"A\", args = (1,))]]", "empty item in the list"},
        {"[[cookcc::rule (s, \"A\", args = 1x)]]",
         "expected a string, a name or a decimal number, found '1x'"},
        {"[[cookcc::lex (Token::)]]", "expected a name after '::'"},
        {"[[cookcc::lex (L\"a\")]]", "only ordinary and u8 string literals can be used"},
        {"[[cookcc::lex (\"a\") x]]", "expected ',' or ']]' after the attribute, found 'x'"},
        {"[[42]]", "expected an attribute name, found '42'"},
    };
    for (const Case& c : cases)
    {
        CAPTURE (c.group);
        Diagnostics diags;
        std::vector<Tag> tags = parse (c.group, diags);
        CHECK (firstError (diags) == c.error);
        for (const Tag& t : tags)
        {
            CHECK (t.bad ==
                   (std::string (c.error).find ("after the attribute") == std::string::npos));
        }
    }
}

TEST_CASE ("attributeGroupEnd")
{
    CHECK (attributeGroupEnd (lex ("[[a]] x"), 0) == 5);
    CHECK (attributeGroupEnd (lex ("[[a (b [c])]]"), 0) == 11);
    CHECK (attributeGroupEnd (lex ("[ [a]]"), 0) == 5);
    // not a group
    CHECK (attributeGroupEnd (lex ("[a]"), 0) == 0);
    CHECK (attributeGroupEnd (lex ("[[a]"), 0) == 0);
    CHECK (attributeGroupEnd (lex ("[[a] ]"), 0) == 5);
    CHECK (attributeGroupEnd (lex ("x"), 0) == 0);
    CHECK (attributeGroupEnd (lex ("["), 0) == 0);
}

TEST_CASE ("bindArguments")
{
    Diagnostics diags;
    std::vector<Tag> tags = parse ("[[cookcc::rule (s, \"A\", precedence = X)]]", diags);
    BoundArgs bound;
    CHECK (bindArguments (tags[0],
                          {{"lhs", true}, {"rhs", true}, {"args", false}, {"precedence", false}},
                          bound, diags));
    CHECK (bound.get ("lhs")->text == "s");
    CHECK (bound.get ("rhs")->text == "A");
    CHECK (bound.get ("args") == nullptr);
    CHECK (bound.get ("precedence")->text == "X");

    tags = parse ("[[cookcc::tokens (x)]]", diags);
    BoundArgs none;
    CHECK (!bindArguments (tags[0], {}, none, diags));
    CHECK (diags.all ().back ().message == "'cookcc::tokens' takes no arguments");

    tags = parse ("[[cookcc::tokens ()]]", diags);
    CHECK (!bindArguments (tags[0], {}, none, diags));
}

TEST_CASE ("countRhsSymbols")
{
    CHECK (countRhsSymbols ("") == 0);
    CHECK (countRhsSymbols ("A") == 1);
    CHECK (countRhsSymbols ("expr '+' expr") == 3);
    CHECK (countRhsSymbols ("'\\'' x") == 2);
    CHECK (countRhsSymbols ("A (B C)* D") == 3);
    CHECK (countRhsSymbols ("A? B+ C*") == 3);
    CHECK (countRhsSymbols ("A | B C | D") == 2);
    CHECK (countRhsSymbols ("(A | B C) D") == 2);
    CHECK (countRhsSymbols ("stmt_list2") == 1);
    // parentheses without an operator group nothing
    CHECK (countRhsSymbols ("A ( B A )") == 3);
    CHECK (countRhsSymbols ("(A B) C") == 3);
    CHECK (countRhsSymbols ("A ((B) C)") == 3);
    CHECK (countRhsSymbols ("A (C) ((B) C)? D") == 4);
    CHECK (countRhsSymbols ("(D | (D A) B) C") == 2);
    CHECK (countRhsSymbols ("(A B)+ C") == 2);
    CHECK (countRhsSymbols ("C (A B)?") == 2);
    // not symbols
    CHECK (countRhsSymbols ("A )") == -1);
    CHECK (countRhsSymbols ("A ()") == -1);
    CHECK (countRhsSymbols ("(A") == -1);
    CHECK (countRhsSymbols ("'ab'") == -1);
    CHECK (countRhsSymbols ("'\\") == -1);
    CHECK (countRhsSymbols ("A ; B") == -1);
}

TEST_CASE ("isIdentifier")
{
    CHECK (isIdentifier ("a"));
    CHECK (isIdentifier ("_A1"));
    CHECK (!isIdentifier (""));
    CHECK (!isIdentifier ("1a"));
    CHECK (!isIdentifier ("a b"));
    CHECK (!isIdentifier ("a-b"));
}

TEST_CASE ("the places in a raw string with \\r\\n")
{
    std::string text;
    std::vector<std::size_t> offsets;
    CHECK (decodeStringLiteral ("R\"(a\r\nb)\"", text, &offsets) == "");
    CHECK (text == "a\nb");
    // R"( is 3 characters; the last one is that of )"
    CHECK (offsets == std::vector<std::size_t>{3, 4, 6, 7});
}
