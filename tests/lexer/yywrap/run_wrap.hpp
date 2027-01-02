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

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

/**
 * What the lexers of these tests share. Their yyWrap () switches to the lexer state S.
 *
 * @tparam  Lexer
 *          the grammar class. It has a function "void beginS ()".
 */
template <class Lexer> class WrapRunner
{
public:
    /**
     * What yyWrap () does.
     *
     * @return  true at the end of all input.
     */
    bool
    wrap ()
    {
        ++m_wraps;
        if (m_mode == "begin")
        {
            return m_wraps > 1 || next ("aa");
        }
        if (m_mode == "across")
        {
            return m_wraps > 1 || next ("3a");
        }
        if (m_mode == "across2")
        {
            // only the second switch changes the state
            if (m_wraps == 1)
            {
                self ().yySetInput (std::string_view ("2"));
                return false;
            }
            return m_wraps > 2 || next ("3a");
        }
        if (m_mode == "end")
        {
            self ().beginS ();
            return true;
        }
        if (m_mode == "pop")
        {
            // an input after yyPopInput ()
            if (m_wraps == 1)
            {
                self ().yyPushInput (std::string_view (""));
                self ().yySetInput (std::string_view ("1"));
                return false;
            }
            if (self ().yyInputStackSize () == 0)
            {
                return true;
            }
            self ().yyPopInput ();
            return next ("a");
        }
        if (m_mode == "bol" || m_mode == "notbol")
        {
            if (m_wraps > 1)
            {
                return true;
            }
            self ().yySetBOL (m_mode == "bol");
            return next ("aa");
        }
        if (m_mode == "readfail0" || m_mode == "readfail1")
        {
            // the next input fails, before its first or its second char
            if (m_wraps > 1)
            {
                return true;
            }
            next ("");
            m_failing.reset (new FailingInput ("3a", m_mode == "readfail0" ? 0 : 1));
            self ().yySetInput (m_failing->stream);
            return false;
        }
        if (m_mode == "poptext")
        {
            // yyPopInput () brings back text, which is matched in the new state
            if (m_wraps == 1)
            {
                throw std::runtime_error ("wrap");
            }
            if (self ().yyInputStackSize () == 0)
            {
                return true;
            }
            self ().yyPopInput ();
            self ().beginS ();
            return false;
        }
        // yyWrap () itself fails after the switch
        if (m_mode == "push" && self ().yyInputStackSize () > 0)
        {
            self ().yyPopInput ();
            return false;
        }
        if (m_mode == "reset" && m_wraps == 1)
        {
            self ().yyBegin (Lexer::INITIAL);
            throw std::runtime_error ("wrap");
        }
        if (m_wraps == 1)
        {
            next (m_mode == "throw" ? "3a" : m_mode == "push" ? "" : "a");
            throw std::runtime_error ("wrap");
        }
        return true;
    }

    /**
     * Prints the tokens of an input, with the state that each was matched in. It has to be the same
     * for all sizes of the buffer.
     *
     * @param   mode
     *          what yyWrap () does.
     * @param   input
     *          the first input.
     */
    static void
    run (const char* mode, const std::string& input)
    {
        std::string first;
        for (std::size_t size : {4096, 2, 1})
        {
            Lexer lexer;
            lexer.m_mode = mode;
            lexer.yySetBufferSize (size);
            lexer.yySetInput (std::string_view (input));
            if (lexer.m_mode == "reset")
            {
                // the token that is interrupted is in the state S
                lexer.beginS ();
            }
            lexer.lexAll ();
            if (size == 4096)
            {
                first = lexer.m_out;
                std::cout << mode << " '";
                printText (input);
                std::cout << "' ->" << first << "\n";
            }
            else if (lexer.m_out != first)
            {
                std::cout << "  buffer size " << size << " ->" << lexer.m_out << "\n";
            }
        }
    }

protected:
    /**
     * Adds a token to the output.
     *
     * @param   state
     *          the state that it was matched in.
     */
    void
    add (const char* state)
    {
        std::string_view text = self ().yyText ();
        m_out += std::string (" ") + state + ":" + (text == "\n" ? "\\n" : std::string (text));
    }

private:
    struct FailingInput
    {
        FailingInput (const std::string& text, int failAt)
            : buffer (text, failAt)
            , stream (&buffer)
        {
        }

        FailingBuffer buffer;
        std::istream stream;
    };

    Lexer&
    self ()
    {
        return static_cast<Lexer&> (*this);
    }

    bool
    next (std::string_view text)
    {
        self ().yySetInput (text);
        self ().beginS ();
        return false;
    }

    void
    lexAll ()
    {
        for (;;)
        {
            try
            {
                if (self ().yyLex () == 0)
                {
                    return;
                }
            }
            catch (const std::runtime_error&)
            {
                m_out += " retry";
                if (m_mode == "throwbegin")
                {
                    // this decides, and not the state that the token had
                    self ().beginS ();
                }
                else if (m_mode == "drop")
                {
                    self ().yyResetBuffer ();
                }
                else if (m_mode == "reset")
                {
                    self ().yyReset ();
                    self ().yySetInput (std::string_view ("a"));
                }
                else if (m_mode == "poptext")
                {
                    self ().yyPushInput (std::string_view (""));
                }
                else if (m_mode == "push")
                {
                    self ().yyPushInput (std::string_view ("a"));
                }
            }
        }
    }

    std::string m_mode;
    std::string m_out;
    int m_wraps = 0;
    std::unique_ptr<FailingInput> m_failing;
};
