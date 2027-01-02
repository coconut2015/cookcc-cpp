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

#include "../bol/run_error.hpp"

#include <deque>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

/** What the lexer said about the position of a token. */
struct Place
{
    std::string name;
    std::size_t line;
    std::size_t column;
    std::size_t offset;
    std::size_t endLine;
    std::size_t endColumn;
    std::size_t endOffset;

    std::string
    str () const
    {
        std::ostringstream out;
        out << (name.empty () ? "none" : name) << " " << line << ":" << column << "@" << offset
            << "-" << endLine << ":" << endColumn << "@" << endOffset;
        return out.str ();
    }
};

/**
 * CookCC's LexerPositionTest. The lexer records the position of each token. "#name;" includes the
 * input with that name, and "#end;" leaves the current input before its end. Everything after the
 * ";" stays on the same line, so a token can start in an included input and end in the one that
 * included it.
 *
 * @tparam  Lexer
 *          the grammar class.
 */
template <class Lexer> class PositionRunner
{
public:
    /** A token, or the position of a "#...;" token after its action changed the input. */
    struct Token
    {
        Place place;
        std::string text;
    };

    /** The texts of the inputs, by name. */
    std::map<std::string, std::string> inputs;
    std::vector<Token> tokens;
    std::vector<Place> after;

    /**
     * Records the current token.
     */
    void
    token ()
    {
        tokens.push_back ({place (), std::string (self ().yyText ())});
    }

    Place
    place ()
    {
        Lexer& lexer = self ();
        return {lexer.yyInputName (), lexer.yyLine (),      lexer.yyColumn (),   lexer.yyOffset (),
                lexer.yyEndLine (),   lexer.yyEndColumn (), lexer.yyEndOffset ()};
    }

    void
    include ()
    {
        token ();
        std::string name (self ().yyText ().substr (1, self ().yyLength () - 2));
        self ().yyPushInput (std::string_view (inputs.at (name)), name);
        // the position of the token is still there
        after.push_back (place ());
    }

    void
    end ()
    {
        token ();
        if (self ().yyInputStackSize () > 0)
        {
            self ().yyPopInput ();
        }
        after.push_back (place ());
    }

    bool
    wrap ()
    {
        if (self ().yyInputStackSize () > 0)
        {
            self ().yyPopInput ();
            return false;
        }
        return true;
    }

    /** Runs all tests, and prints what they find. */
    static void
    runAll ()
    {
        positions ();
        includes ();
        changedInput ();
        resets ();
        errors ();
        random ();
        orders ();
    }

private:
    Lexer&
    self ()
    {
        return static_cast<Lexer&> (*this);
    }

    static void
    check (bool ok, const std::string& what)
    {
        if (!ok)
        {
            std::cout << "FAILED: " << what << "\n";
        }
    }

    /** Scans the input "main" to its end. */
    static std::unique_ptr<Lexer>
    scan (const std::map<std::string, std::string>& texts, std::size_t bufferSize)
    {
        auto lexer = std::make_unique<Lexer> ();
        lexer->inputs = texts;
        if (bufferSize > 0)
        {
            lexer->yySetBufferSize (bufferSize);
        }
        std::istringstream in (texts.at ("main"));
        lexer->yySetInput (in, "main");
        int token = 1;
        while (token != 0)
        {
            token = lexer->yyLex ();
            // the position stays after yyLex () returns
            check (lexer->tokens.back ().place.str () == lexer->place ().str (), "after yyLex ()");
        }
        return lexer;
    }

    /** The position of a char, by counting from the start of its input. */
    static std::string
    count (const std::string& text, std::size_t offset)
    {
        std::size_t line = 1;
        std::size_t column = 1;
        for (std::size_t i = 0; i < offset; ++i)
        {
            ++column;
            if (text[i] == '\n')
            {
                ++line;
                column = 1;
            }
        }
        return std::to_string (line) + ":" + std::to_string (column) + "@" +
               std::to_string (offset);
    }

    /** Checks the tokens of a scan against positions counted from the inputs. */
    static void
    checkAll (const Lexer& lexer)
    {
        using Char = std::pair<std::string, std::size_t>;
        std::deque<Char> chars;
        auto push = [&] (const std::string& name)
        {
            for (std::size_t i = lexer.inputs.at (name).size (); i > 0; --i)
            {
                chars.emplace_front (name, i - 1);
            }
        };
        push ("main");
        const std::string& main = lexer.inputs.at ("main");
        std::size_t changes = 0;
        for (const Token& token : lexer.tokens)
        {
            std::string start = "main " + count (main, main.size ());
            std::string end = count (main, main.size ());
            for (std::size_t i = 0; i < token.text.size (); ++i)
            {
                if (chars.empty ())
                {
                    check (false, "too many chars");
                    return;
                }
                Char c = chars.front ();
                chars.pop_front ();
                const std::string& text = lexer.inputs.at (c.first);
                check (text[c.second] == token.text[i], "the char of " + token.text);
                if (i == 0)
                {
                    start = c.first + " " + count (text, c.second);
                }
                // a token ends right after its last char
                end = count (text, c.second + 1);
            }
            check (token.place.str () == start + "-" + end, "'" + token.text + "' is at " +
                                                                token.place.str () + ", not " +
                                                                start + "-" + end);
            if (token.text.size () > 2 && token.text[0] == '#')
            {
                check (lexer.after.at (changes++).str () == start + "-" + end,
                       "after the action of " + token.text);
                if (token.text != "#end;")
                {
                    push (token.text.substr (1, token.text.size () - 2));
                }
            }
        }
        check (chars.empty (), "chars left");
        check (changes == lexer.after.size (), "changes of the input");
    }

    static void
    positions ()
    {
        std::cout << "positions\n";
        auto lexer = scan ({{"main", "ab\n\tcd 12\ne"}}, 0);
        for (const Token& token : lexer->tokens)
        {
            std::cout << "  " << token.place.str () << " ";
            printText (token.text);
            std::cout << "\n";
        }
        checkAll (*scan ({{"main", ""}}, 0));
        // a token of many chars and lines, which the buffer has to grow for
        std::string text = "<";
        for (int i = 0; i < 3000; ++i)
        {
            text += i % 7 == 0 ? "\n" : "ab";
        }
        for (std::size_t bufferSize : {0, 1, 100})
        {
            checkAll (*scan ({{"main", text + "> ab"}}, bufferSize));
        }
    }

    static void
    includes ()
    {
        std::cout << "includes\n";
        auto lexer = scan ({{"main", "a\n b #inner;c\n#empty;d\n #empty;"},
                            {"inner", "x\n#empty;y\nz"},
                            {"empty", ""}},
                           0);
        checkAll (*lexer);
        for (const Token& token : lexer->tokens)
        {
            // "z" is at the end of the included input, and "c" right after the include
            if (token.text == "zc" || token.text[0] == '#')
            {
                std::cout << "  " << token.place.str () << " " << token.text << "\n";
            }
        }
        // what is left of the included input in the buffer keeps its own position, also when
        // another one is included from it
        checkAll (*scan (
            {{"main", "a #inner;b\nc"}, {"inner", "\n#end;x\n#last;y\nz"}, {"last", "\n\nq"}}, 0));
    }

    static void
    changedInput ()
    {
        std::cout << "yySetInput\n";
        Lexer lexer;
        std::cout << "  " << lexer.place ().str () << "\n";
        lexer.yySetInput (std::string_view ("\n\nab"), "first");
        while (lexer.yyLex () != 0)
        {
        }
        std::cout << "  " << lexer.place ().str () << "\n";
        // each input starts at line 1
        lexer.yySetInput (std::string_view ("\ncd"), "second");
        std::cout << "  " << lexer.yyLex () << " " << lexer.place ().str () << "\n";
        // the name is optional, and the one before does not stay
        lexer.yySetInput (std::string_view ("ef"));
        std::cout << "  " << lexer.yyLex () << " " << lexer.place ().str () << "\n";
        // the last of several inputs counts
        lexer.yySetInput (std::string_view ("\n"), "third");
        lexer.yySetInput (std::string_view ("gh"), "fourth");
        std::cout << "  " << lexer.yyLex () << " " << lexer.place ().str () << "\n";
        // the chars in the buffer are still from the input before
        lexer.yySetInput (std::string_view ("ab cd"), "fifth");
        std::cout << "  " << lexer.yyLex () << " " << lexer.place ().str () << "\n";
        lexer.yySetInput (std::string_view ("ef"), "sixth");
        std::cout << "  " << lexer.yyLex () << " " << lexer.place ().str () << "\n";
        checkEnd (lexer);
    }

    static void
    checkEnd (Lexer& lexer)
    {
        check (lexer.yyLex () == 0, "not at the end");
    }

    static void
    resets ()
    {
        std::cout << "resets\n";
        {
            // the chars that are dropped were read from the input
            Lexer lexer;
            lexer.yySetInput (std::string_view ("ab\n\ncd"), "main");
            lexer.yyLex ();
            lexer.yyResetBuffer ();
            std::cout << "  " << lexer.place ().str () << "\n";
            checkEnd (lexer);
            std::cout << "  " << lexer.place ().str () << "\n";
        }
        {
            // the next token is the first one of the second input
            Lexer lexer;
            lexer.yySetInput (std::string_view ("ab\ncd"), "first");
            lexer.yyLex ();
            lexer.yySetInput (std::string_view ("ef"), "second");
            lexer.yyResetBuffer ();
            std::cout << "  " << lexer.place ().str () << "\n";
            lexer.yyLex ();
            std::cout << "  " << lexer.place ().str () << "\n";
        }
        {
            // nothing was read yet
            Lexer lexer;
            lexer.yySetInput (std::string_view ("ab"), "main");
            lexer.yyResetBuffer ();
            lexer.yyLex ();
            std::cout << "  " << lexer.place ().str () << "\n";
        }
        {
            Lexer lexer;
            lexer.yySetInput (std::string_view ("ab cd"), "first");
            lexer.yyLex ();
            // the chars still in the buffer are from the old input, and yyReset () drops them
            lexer.yySetInput (std::string_view ("\nef"), "second");
            lexer.yyReset ();
            std::cout << "  " << lexer.place ().str () << "\n";
            lexer.yyLex ();
            std::cout << "  " << lexer.place ().str () << "\n";
            // with no new input, the name stays
            lexer.yyReset ();
            std::cout << "  " << lexer.place ().str () << "\n";
        }
    }

    static void
    errors ()
    {
        std::cout << "errors\n";
        {
            // an error that changes nothing
            Lexer lexer;
            lexer.yySetInput (std::string_view ("\nab cd"), "main");
            lexer.yyLex ();
            try
            {
                lexer.yyPopInput ();
                check (false, "yyPopInput () without yyPushInput ()");
            }
            catch (const std::logic_error&)
            {
            }
            std::cout << "  " << lexer.place ().str () << "\n";
            lexer.yyLex ();
            std::cout << "  " << lexer.place ().str () << "\n";
        }
        // an input that throws once, at each place
        const std::string text = "a\n<\nb>12\ncd";
        for (int failAt = 0; failAt <= static_cast<int> (text.size ()); ++failAt)
        {
            Lexer lexer;
            lexer.inputs["main"] = text;
            FailingBuffer buffer (text, failAt);
            std::istream in (&buffer);
            lexer.yySetInput (in, "main");
            int thrown = 0;
            for (int token = 1; token != 0;)
            {
                try
                {
                    token = lexer.yyLex ();
                }
                catch (const std::runtime_error&)
                {
                    ++thrown;
                }
            }
            check (thrown == 1, "one exception");
            checkAll (lexer);
        }
        // an action that throws after the token was matched
        Lexer lexer;
        lexer.yySetInput (std::string_view ("a\n!\nb"), "main");
        for (int i = 0; i < 2; ++i)
        {
            try
            {
                lexer.yyLex ();
                std::cout << "  " << lexer.place ().str () << "\n";
            }
            catch (const std::runtime_error&)
            {
                std::cout << "  thrown at " << lexer.place ().str () << "\n";
            }
        }
        lexer.yyLex ();
        std::cout << "  " << lexer.place ().str () << "\n";
    }

    static std::string
    randomText (std::mt19937& random, const std::vector<std::string>& more)
    {
        static const std::vector<std::string> pieces = {
            "ab", "c",    " ",    "\n",      "\n\n",    "\t", "\r\n",     "\r",
            "12", "3\n",  "4\nd", "%%5",     "%%\n\n6", "%%", "<a\nb\n>", "<\n",
            ">",  "@\nx", "@xy",  "@\n\n\n", "@",       ";",  "#"};
        std::string text;
        for (std::size_t n = random () % 12; n > 0; --n)
        {
            std::size_t i = random () % (pieces.size () + more.size ());
            text += i < pieces.size () ? pieces[i] : more[i - pieces.size ()];
        }
        return text;
    }

    static void
    random ()
    {
        std::cout << "random\n";
        std::mt19937 random (97);
        std::size_t changes = 0;
        for (int i = 0; i < 2000; ++i)
        {
            // "#end;" only with all chars in the buffer, since it drops the rest
            static constexpr std::size_t sizes[] = {0, 1, 2, 7};
            const std::size_t bufferSize = sizes[i % 4];
            const std::string end = bufferSize == 0 ? "#end;" : ";";
            std::map<std::string, std::string> texts;
            texts["f3"] = randomText (random, {});
            texts["f2"] = randomText (random, {"#f3;", "#f3;", end});
            texts["f1"] = randomText (random, {"#f2;", "#f3;", "#f2;", end});
            texts["main"] = randomText (random, {"#f1;", "#f2;", "#f1;", "#f3;"});
            auto lexer = scan (texts, bufferSize);
            checkAll (*lexer);
            changes += lexer->after.size ();
        }
        check (changes > 1000, "too few includes");
    }

    /**
     * Switches and drops inputs between tokens, in random orders. What is still in the buffer then
     * depends on the lexer, so this looks up each position in the input that it names.
     */
    static void
    orders ()
    {
        std::cout << "orders\n";
        std::mt19937 random (98);
        std::size_t checked = 0;
        std::size_t crossed = 0;
        for (int i = 0; i < 2000; ++i)
        {
            Lexer lexer;
            // views into these stay valid, since a map does not move its values
            std::map<std::string, std::string>& texts = lexer.inputs;
            auto add = [&] ()
            {
                std::string text;
                for (std::size_t n = random () % 15; n > 0; --n)
                {
                    text += "abcdefghijklmnopqrstuvwxyz\n\n\n  "[random () % 31];
                }
                return texts.emplace ("in" + std::to_string (texts.size ()), text).first;
            };
            if (random () % 2 == 0)
            {
                lexer.yySetBufferSize (random () % 8 + 1);
            }
            for (int step = 0; step < 30; ++step)
            {
                switch (random () % 12)
                {
                    case 0:
                    {
                        auto in = add ();
                        lexer.yySetInput (std::string_view (in->second), in->first);
                        break;
                    }
                    case 1:
                    case 2:
                    {
                        auto in = add ();
                        lexer.yyPushInput (std::string_view (in->second), in->first);
                        break;
                    }
                    case 3:
                        if (lexer.yyInputStackSize () > 0)
                        {
                            lexer.yyPopInput ();
                        }
                        break;
                    case 4:
                        lexer.yyResetBuffer ();
                        break;
                    case 5:
                        if (random () % 4 == 0)
                        {
                            // it does not rewind the input, so set another one
                            lexer.yyReset ();
                            auto in = add ();
                            lexer.yySetInput (std::string_view (in->second), in->first);
                        }
                        break;
                    default:
                        lexer.yyLex ();
                        break;
                }
            }
            for (const Token& token : lexer.tokens)
            {
                if (!token.place.name.empty ())
                {
                    ++checked;
                    crossed += checkPlace (texts, token) ? 1 : 0;
                }
            }
        }
        check (checked > 10000 && crossed > 100, "too few tokens");
    }

    /**
     * Checks a token against the input that it names.
     *
     * @return  whether it ends in another input.
     */
    static bool
    checkPlace (const std::map<std::string, std::string>& texts, const Token& token)
    {
        const Place& p = token.place;
        const std::string& text = texts.at (p.name);
        const std::string what = "'" + token.text + "' at " + p.str () + " of '" + text + "'";
        auto at = [] (std::size_t line, std::size_t column, std::size_t offset)
        {
            return std::to_string (line) + ":" + std::to_string (column) + "@" +
                   std::to_string (offset);
        };
        if (p.offset > text.size () || at (p.line, p.column, p.offset) != count (text, p.offset))
        {
            check (false, "start of " + what);
            return false;
        }
        const std::string end = at (p.endLine, p.endColumn, p.endOffset);
        const std::size_t length = token.text.size ();
        if (text.compare (p.offset, length, token.text) == 0 && p.offset + length <= text.size () &&
            end == count (text, p.offset + length))
        {
            return false;
        }
        // it goes on in another input, which has its last char
        check (length > 1 && text[p.offset] == token.text[0], "first char of " + what);
        for (const auto& other : texts)
        {
            if (p.endOffset > 0 && p.endOffset <= other.second.size () &&
                other.second[p.endOffset - 1] == token.text.back () &&
                end == count (other.second, p.endOffset))
            {
                return true;
            }
        }
        check (false, "end of " + what);
        return false;
    }
};
