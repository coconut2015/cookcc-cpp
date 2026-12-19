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

// The parts of the generated lexer that do not depend on the grammar. They go inside the
// generated class template, after the tables and the yy_ constants the header writer emits, so
// that if constexpr leaves out what a lexer does not use. This follows CookCC's Java template
// (templates/java/class.ftl) without the end-of-buffer marker (-eob off) and without positions.
namespace cookcc::codegen
{
    const char* const LEXER_RUNTIME = R"cookcc(
public:
    /**
     * Reads from a stream. The stream must stay alive while the lexer reads it. The lexer reads
     * what the stream has buffered; std::cin buffers nothing while it is synchronized with C's
     * stdio, so call std::ios::sync_with_stdio (false) before reading it, or it goes a char at a
     * time.
     */
    void setInput (std::istream& is)
    {
        _yyInput = YYInput{};
        _yyInput.stream = &is;
    }

    /**
     * Reads from text in memory. The text must stay alive while the lexer reads it.
     */
    void setInput (std::string_view text)
    {
        _yyInput = YYInput{};
        _yyInput.data = text.data ();
        _yyInput.size = text.size ();
    }

    /**
     * Reads from is until it ends, then goes back to the current input where it stopped. Call
     * yyPopInput () in an <<EOF>> action or in yyWrap () to go back.
     */
    void yyPushInput (std::istream& is)
    {
        yyPushCurrentInput ();
        setInput (is);
    }

    void yyPushInput (std::string_view text)
    {
        yyPushCurrentInput ();
        setInput (text);
    }

    /**
     * Goes back to the input before the last yyPushInput ().
     */
    void yyPopInput ()
    {
        if constexpr (yy_bol || yy_lineMode)
        {
            yySaveNewLine ();
        }
        if (_yyInputStack.empty ())
        {
            throw std::logic_error ("yyPopInput () without yyPushInput ()");
        }
        YYSavedInput saved = std::move (_yyInputStack.back ());
        _yyInputStack.pop_back ();
        _yyInput = saved.input;

        // the characters not yet matched go first, then those left over from the saved input
        std::size_t curLen = _yyBufferEnd - _yyMatchStart;
        std::size_t total = curLen + saved.leftOver.size ();
        if (_yyBuffer.size () < total)
        {
            std::vector<char> buffer (std::max (total, _yyBufferSize));
            std::copy (_yyBuffer.begin () + static_cast<std::ptrdiff_t> (_yyMatchStart),
                       _yyBuffer.begin () + static_cast<std::ptrdiff_t> (_yyBufferEnd), buffer.begin ());
            _yyBuffer.swap (buffer);
        }
        else if (curLen > 0)
        {
            std::memmove (_yyBuffer.data (), _yyBuffer.data () + _yyMatchStart, curLen);
        }
        std::copy (saved.leftOver.begin (), saved.leftOver.end (),
                   _yyBuffer.begin () + static_cast<std::ptrdiff_t> (curLen));
        _yyMatchStart = 0;
        _yyBufferEnd = total;
    }

    /**
     * The number of inputs saved by yyPushInput ().
     */
    std::size_t yyInputStackSize () const
    {
        return _yyInputStack.size ();
    }

    /**
     * The text of the current token. It points into the lexer's buffer and stays valid until
     * the next call to yyLex ().
     */
    std::string_view yyText () const
    {
        return std::string_view (_yyBuffer.data () + _yyTextStart, _yyMatchStart - _yyTextStart);
    }

    /**
     * The length of the current token as matched; yyLess () does not change it.
     */
    std::size_t yyLength () const
    {
        return _yyLength;
    }

    /**
     * Writes the current token to the standard output.
     */
    void echo () const
    {
        std::string_view text = yyText ();
        std::fwrite (text.data (), 1, text.size (), stdout);
    }

    /**
     * Keeps the first n characters of the current token and puts the rest back.
     */
    void yyLess (std::size_t n)
    {
        if (n > _yyMatchStart - _yyTextStart)
        {
            throw std::out_of_range ("yyLess () called with " + std::to_string (n) +
                                     ", more than the length of the token");
        }
        _yyMatchStart = _yyTextStart + n;
    }

    /**
     * Switches to a lexer state, such as INITIAL. Use the constants: their values depend on the
     * table format.
     */
    void begin (int baseState)
    {
        _yyBaseState = baseState;
    }

    void yyPushLexerState (int newState)
    {
        _yyLexerStack.push_back (_yyBaseState);
        begin (newState);
    }

    void yyPopLexerState ()
    {
        if (_yyLexerStack.empty ())
        {
            throw std::logic_error ("yyPopLexerState () without yyPushLexerState ()");
        }
        begin (_yyLexerStack.back ());
        _yyLexerStack.pop_back ();
    }

    /**
     * Whether the current token starts at the beginning of a line.
     */
    bool isBOL () const
    {
        return _yyBOL;
    }

    /**
     * Says whether the next token starts at the beginning of a line.
     */
    void setBOL (bool bol)
    {
        _yyIsNextBOL = bol;
    }

    /**
     * The line number, counted from 1, in line mode.
     */
    long getLineNumber () const
    {
        return _yyLineNumber;
    }

    /**
     * Drops the characters read but not matched yet.
     */
    void yyResetBuffer ()
    {
        if constexpr (yy_bol || yy_lineMode)
        {
            yySaveNewLine ();
        }
        if constexpr (yy_lineMode)
        {
            for (std::size_t i = _yyMatchStart; i < _yyBufferEnd; ++i)
            {
                if (_yyBuffer[i] == '\n')
                {
                    ++_yyDroppedLines;
                }
            }
        }
        _yyMatchStart = 0;
        _yyBufferEnd = 0;
    }

    /**
     * Sets the size of the buffer, 4096 by default. The buffer still grows for longer tokens.
     */
    void setBufferSize (std::size_t bufferSize)
    {
        if (_yyBufferEnd > _yyMatchStart)
        {
            throw std::logic_error ("cannot change the lexer buffer size at this moment");
        }
        if constexpr (yy_bol || yy_lineMode)
        {
            yySaveNewLine ();
        }
        _yyBufferSize = std::max<std::size_t> (bufferSize, 1);
        _yyMatchStart = 0;
        _yyBufferEnd = 0;
        _yyBuffer.clear ();
    }

    /**
     * Scans the input. It returns at the first action that returns a token.
     */
    int yyLex ()
    {
        if constexpr (yy_bol || yy_lineMode)
        {
            if (_yyTokenUnchecked)
            {
                // the action of the last token returned
                yyCheckNewLine ();
            }
        }

        for (;;)
        {
            int state = _yyBaseState;
            if constexpr (yy_bol)
            {
                _yyBOL = _yyIsNextBOL;
                _yyIsNextBOL = false;
                if (yy_bolStates && _yyBOL)
                {
                    state += yy_row;
                }
            }

            std::size_t matchedLength = 0;
            std::size_t bufferEnd = _yyBufferEnd;
            std::size_t lookahead = _yyMatchStart;
            int backupState = state;
            std::size_t backupLength = 0;

            // the DFA lookup
            for (;;)
            {
                if (lookahead < bufferEnd)
                {
                    unsigned char ch = static_cast<unsigned char> (_yyBuffer[lookahead]);
                    int toState = yyNext (state, ch);
                    if (toState == 0)
                    {
                        if constexpr (yy_backup)
                        {
                            state = backupState;
                            matchedLength = backupLength;
                        }
                        break;
                    }
                    state = toState;
                    ++lookahead;
                    ++matchedLength;
                    if constexpr (yy_backup)
                    {
                        if (yyAccept (state) > 0)
                        {
                            backupState = state;
                            backupLength = matchedLength;
                        }
                    }
                    if constexpr (yy_lineMode)
                    {
                        if (ch == '\n')
                        {
                            if constexpr (yy_backup)
                            {
                                state = backupState;
                                matchedLength = backupLength;
                            }
                            break;
                        }
                    }
                }
                else
                {
                    std::size_t lookPos = lookahead - _yyMatchStart;
                    bool refresh = yyRefreshBuffer ();
                    bufferEnd = _yyBufferEnd;
                    lookahead = _yyMatchStart + lookPos;
                    if (!refresh)
                    {
                        // <<EOF>>
                        int toState = yyNext (state, yy_eof);
                        if (toState != 0)
                        {
                            state = toState;
                        }
                        else if constexpr (yy_backup)
                        {
                            state = backupState;
                            matchedLength = backupLength;
                        }
                        break;
                    }
                }
            }

            _yyTextStart = _yyMatchStart;
            _yyMatchStart += matchedLength;
            _yyLength = matchedLength;
            if constexpr (yy_groups)
            {
                _yyGroupCase = 0;
            }
            if constexpr (yy_bol || yy_lineMode)
            {
                _yyTokenUnchecked = true;
            }
)cookcc"
                                      R"cookcc(
            int token = 0;
            if (yyAction (yyAccept (state), token))
            {
                return token;
            }
            if constexpr (yy_bol || yy_lineMode)
            {
                yyCheckNewLine ();
            }
        }
    }

    /**
     * Starts over: the lexer state, the buffer, the input stack and the parser. The input
     * stays.
     */
    void reset ()
    {
        _yyMatchStart = 0;
        _yyBufferEnd = 0;
        _yyBaseState = 0;
        _yyTextStart = 0;
        _yyLength = 0;
        _yyGroupCase = 0;
        _yyLexerStack.clear ();
        _yyInputStack.clear ();
        _yyIsNextBOL = true;
        _yyBOL = true;
        _yyLineNumber = 1;
        _yyDroppedLines = 0;
        _yyTokenUnchecked = false;
        _yyNewLineSaved = false;
        yyResetParser ();
    }

private:
    struct YYInput
    {
        std::istream* stream = nullptr;
        const char* data = nullptr;
        std::size_t size = 0;
        std::size_t pos = 0;

        // Reads what is available, at least one char unless the input is at its end; -1 at
        // the end. Like Java's InputStream.read, it does not wait for more than one char.
        long read (char* buffer, std::size_t n)
        {
            if (stream)
            {
                std::streambuf* sb = stream->rdbuf ();
                if (!sb || !*stream)
                {
                    return -1;
                }
                std::streamsize avail = sb->in_avail ();
                if (avail > 0)
                {
                    return static_cast<long> (
                        sb->sgetn (buffer, std::min (avail, static_cast<std::streamsize> (n))));
                }
                auto c = sb->sbumpc ();
                if (std::char_traits<char>::eq_int_type (c, std::char_traits<char>::eof ()))
                {
                    stream->setstate (std::ios_base::eofbit);
                    return -1;
                }
                buffer[0] = std::char_traits<char>::to_char_type (c);
                // reading the char may have filled the stream's buffer: take the rest of it
                std::streamsize more = n > 1 ? sb->in_avail () : 0;
                if (more > 0)
                {
                    more = sb->sgetn (buffer + 1,
                                      std::min (more, static_cast<std::streamsize> (n - 1)));
                }
                return 1 + static_cast<long> (std::max<std::streamsize> (more, 0));
            }
            if (pos >= size)
            {
                return -1;
            }
            std::size_t count = std::min (n, size - pos);
            std::memcpy (buffer, data + pos, count);
            pos += count;
            return static_cast<long> (count);
        }
    };

    struct YYSavedInput
    {
        YYInput input;
        std::string leftOver;
    };

    Derived& self ()
    {
        return static_cast<Derived&> (*this);
    }

    void yyPushCurrentInput ()
    {
        if constexpr (yy_bol || yy_lineMode)
        {
            yySaveNewLine ();
        }
        YYSavedInput saved;
        saved.input = _yyInput;
        saved.leftOver.assign (_yyBuffer.data () + _yyMatchStart, _yyBufferEnd - _yyMatchStart);
        _yyInputStack.push_back (std::move (saved));
        _yyMatchStart = 0;
        _yyBufferEnd = 0;
    }

    // Checks whether the last token ended with a '\n'. This is done after its action, since the
    // action may put the '\n' back into the buffer. If the action returned, it is done at the
    // start of the next yyLex () call.
    void yyCheckNewLine ()
    {
        if (_yyNewLineSaved || (_yyMatchStart > 0 && _yyBuffer[_yyMatchStart - 1] == '\n'))
        {
            if constexpr (yy_bol)
            {
                _yyIsNextBOL = true;
            }
            if constexpr (yy_lineMode)
            {
                // if the token is empty, the '\n' is from the token before it
                if (_yyNewLineSaved || _yyMatchStart != _yyTextStart)
                {
                    ++_yyLineNumber;
                }
            }
        }
        if constexpr (yy_lineMode)
        {
            _yyLineNumber += _yyDroppedLines;
            _yyDroppedLines = 0;
        }
        _yyTokenUnchecked = false;
        _yyNewLineSaved = false;
    }

    // Called before the buffer is replaced, to remember for yyCheckNewLine () that the last
    // token ended with a '\n'.
    void yySaveNewLine ()
    {
        if (_yyTokenUnchecked && _yyMatchStart > 0 && _yyMatchStart != _yyTextStart &&
            _yyBuffer[_yyMatchStart - 1] == '\n')
        {
            _yyNewLineSaved = true;
        }
    }

    // Reads more of the input; false at its end.
    bool yyRefreshBuffer ()
    {
        if (_yyBuffer.empty ())
        {
            _yyBuffer.resize (_yyBufferSize);
        }
        // the number of characters not yet consumed
        std::size_t pending = _yyBufferEnd - _yyMatchStart;
        if (_yyMatchStart > 0)
        {
            if (_yyBufferEnd > _yyMatchStart)
            {
                std::memmove (_yyBuffer.data (), _yyBuffer.data () + _yyMatchStart, pending);
                _yyBufferEnd = pending;
            }
            else
            {
                _yyBufferEnd = 0;
            }
            _yyMatchStart = 0;
        }
        else if (_yyBufferEnd == _yyBuffer.size ())
        {
            _yyBuffer.resize (_yyBuffer.size () + std::max<std::size_t> (1, _yyBuffer.size () / 2));
        }

        long readSize = _yyInput.read (_yyBuffer.data () + _yyBufferEnd, _yyBuffer.size () - _yyBufferEnd);
        if (readSize > 0)
        {
            _yyBufferEnd += static_cast<std::size_t> (readSize);
        }
        else if constexpr (yy_yywrap)
        {
            // at the end of the input: if yyWrap () returns false, there is more
            if (readSize < 0 && !self ().yyWrap ())
            {
                // yyWrap () may have restored characters into the buffer, such as the ones
                // yyPopInput () brings back after an include. Then it is not the end yet even
                // if the restored input itself is at its end.
                bool refresh = yyRefreshBuffer ();
                return refresh || (_yyBufferEnd - _yyMatchStart) > pending;
            }
        }
        return readSize >= 0;
    }
)cookcc"
                                      R"cookcc(
    // finds the first character in ranges (the first and the last character of each range), or
    // the end of the token
    std::size_t yyGroupScan (std::size_t pos, const unsigned char* ranges, std::size_t count) const
    {
        for (; pos < _yyGroupLength; ++pos)
        {
            unsigned char ch = static_cast<unsigned char> (_yyBuffer[_yyTextStart + pos]);
            for (std::size_t i = 0; i < count; i += 2)
            {
                if (ch >= ranges[i] && ch <= ranges[i + 1])
                {
                    return pos;
                }
            }
        }
        return pos;
    }

    std::string_view yyGroupText (std::size_t start, std::size_t end) const
    {
        return std::string_view (_yyBuffer.data () + _yyTextStart + start, end - start);
    }

    // Finds where the text of a rule with variable trailing context, r/s, ends: at the end of
    // the longest r whose rest matches s. head is a DFA for r, tail a DFA for s that reads
    // backward. Each state is at an offset in the array: 1 if it accepts, the number of ranges,
    // then the first character, the last character and the next state of each range.
    std::size_t yyTrailSplit (const unsigned short* head, const unsigned short* tail)
    {
        std::size_t length = _yyLength;
        if (_yyTrailEnds.size () <= length)
        {
            _yyTrailEnds.resize (length + 1);
        }
        int state = 0;
        std::size_t pos = 0;
        for (;;)
        {
            _yyTrailEnds[pos] = head[state] != 0;
            if (pos == length ||
                (state = yyTrailMove (head, state,
                                      static_cast<unsigned char> (_yyBuffer[_yyTextStart + pos]))) < 0)
            {
                break;
            }
            ++pos;
        }
        std::size_t limit = pos;
        state = 0;
        for (pos = length;; --pos)
        {
            if (tail[state] != 0 && pos <= limit && _yyTrailEnds[pos])
            {
                return pos;
            }
            if (pos == 0 ||
                (state = yyTrailMove (tail, state,
                                      static_cast<unsigned char> (_yyBuffer[_yyTextStart + pos - 1]))) < 0)
            {
                return length;
            }
        }
    }

    // moves a DFA of yyTrailSplit () on a character; -1 if it cannot
    static int yyTrailMove (const unsigned short* dfa, int state, unsigned char ch)
    {
        int end = state + 2 + 3 * dfa[state + 1];
        for (int i = state + 2; i < end; i += 3)
        {
            if (ch >= dfa[i] && ch <= dfa[i + 1])
            {
                return dfa[i + 2];
            }
        }
        return -1;
    }

    YYInput _yyInput;
    std::vector<YYSavedInput> _yyInputStack;
    std::vector<int> _yyLexerStack;

    std::vector<char> _yyBuffer;
    std::size_t _yyBufferSize = 4096;
    std::size_t _yyMatchStart = 0;
    std::size_t _yyBufferEnd = 0;

    int _yyBaseState = 0;

    std::size_t _yyTextStart = 0;
    std::size_t _yyLength = 0;
    // the pattern that matched the token, if it has named groups, or 0
    int _yyGroupCase = 0;
    // the token length when it was matched, which yyLess () does not change
    std::size_t _yyGroupLength = 0;
    // the places where the text of a rule with variable trailing context can end
    std::vector<bool> _yyTrailEnds;

    // beginning of line (BOL) status
    bool _yyIsNextBOL = true;
    bool _yyBOL = true;
    long _yyLineNumber = 1;
    // the number of '\n' dropped by yyResetBuffer (), counted after the current token
    long _yyDroppedLines = 0;
    // whether yyCheckNewLine () is still to be called for the last token
    bool _yyTokenUnchecked = false;
    // whether the last token ended with a '\n' in a buffer that is now gone
    bool _yyNewLineSaved = false;
)cookcc";
}
