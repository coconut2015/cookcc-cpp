// The option utf8 with positions: bytes for offsets, characters for columns, a byte order mark at
// the start of an input, and random text with bytes that are not part of a character. The test
// decodes each text itself.

// for freopen () with MSVC
#define _CRT_SECURE_NO_WARNINGS

#include "utf8pos_lexer.hpp"

#include "../bol/run_error.hpp"

#include <cstdio>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = Utf8PosLexer, output = "utf8pos_lexer.hpp", utf8 = true,
                        position = true, yywrap = true)]]
Utf8Pos : public Utf8PosLexer<Utf8Pos>
{
public:
    [[cookcc::lex ("[a-z]+")]]
    void letters () { token (); }

    [[cookcc::lex (R"([\x80-\u{10ffff}]+)")]]
    void wide () { token (); }

    [[cookcc::lex ("@")]]
    void enter ()
    {
        token ();
        yyPushInput (std::string_view ("\xEF\xBB\xBF\xC3\xA9z"), "inner");
    }

    [[cookcc::lex ("!")]]
    void drop ()
    {
        token ();
        yyResetBuffer ();
    }

    // what the buffer has of a character stays with the old input, not in front of the new one
    [[cookcc::lex ("#")]]
    void replace ()
    {
        token ();
        yyResetBuffer ();
        yySetInput (std::string_view ("\xC3\xA9z"), "new");
    }

    // the new input is there first, so the buffer has nothing of it
    [[cookcc::lex ("%")]]
    void replaceFirst ()
    {
        token ();
        yySetInput (std::string_view ("\xC3\xA9z"), "new");
        yyResetBuffer ();
    }

    [[cookcc::lex ("~")]]
    void startOver ()
    {
        token ();
        yyReset ();
    }

    [[cookcc::lex (R"(.|\n)")]]
    void other () { token (); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        token ();
        return 0;
    }

    bool
    yyWrap ()
    {
        if (yyInputStackSize () > 0)
        {
            yyPopInput ();
            return false;
        }
        return true;
    }

    static int
    testMain (int, char**)
    {
        std::cout << "cases\n";
        cases ();
        std::cout << "errors\nrandom\n" << std::flush;
        // the default rule writes the bytes that are not part of a character
#ifdef _WIN32
        const char* nothing = "NUL";
#else
        const char* nothing = "/dev/null";
#endif
        if (!std::freopen (nothing, "w", stdout))
        {
            return 2;
        }
        errors ();
        random ();
        return s_failed ? 1 : 0;
    }

private:
    void
    token ()
    {
        std::ostringstream s;
        s << yyInputName () << " " << yyLine () << ":" << yyColumn () << "@" << yyOffset () << "-"
          << yyEndLine () << ":" << yyEndColumn () << "@" << yyEndOffset () << "\n";
        m_out += s.str ();
    }

    static void
    check (const std::string& what, const std::string& actual, const std::string& expected)
    {
        if (actual != expected)
        {
            s_failed = true;
            std::cerr << "FAILED: " << what << "\n--- expected\n"
                      << expected << "--- actual\n"
                      << actual;
        }
    }

    static std::string
    hex (const std::string& text)
    {
        static const char digits[] = "0123456789ABCDEF";
        std::string r;
        for (char c : text)
        {
            unsigned char u = static_cast<unsigned char> (c);
            r += digits[u >> 4];
            r += digits[u & 15];
            r += ' ';
        }
        return r;
    }

    /** Scans a text to its end, from a stream or from memory. */
    static std::string
    scan (const std::string& text, std::size_t bufferSize, bool memory)
    {
        Utf8Pos lexer;
        std::istringstream in (text);
        if (bufferSize > 0)
        {
            lexer.yySetBufferSize (bufferSize);
        }
        if (memory)
        {
            lexer.yySetInput (std::string_view (text), "in");
        }
        else
        {
            lexer.yySetInput (in, "in");
        }
        lexer.yyLex ();
        return lexer.m_out;
    }

    static void
    checkScan (const std::string& text, const std::string& expected)
    {
        for (std::size_t bufferSize : {0, 1, 2, 3, 7})
        {
            for (bool memory : {false, true})
            {
                check (hex (text) + "with buffer " + std::to_string (bufferSize) +
                           (memory ? " from memory" : ""),
                       scan (text, bufferSize, memory), expected);
            }
        }
    }

    /** Cases that were worked out by hand. */
    static void
    cases ()
    {
        const std::string mark = "\xEF\xBB\xBF";
        // 2, 3 and 4 bytes, one column each
        checkScan ("\xC3\xA9"
                   "a\n\xE4\xB8\xAD\xF0\x9F\x98\x80\tb",
                   "in 1:1@0-1:2@2\nin 1:2@2-1:3@3\nin 1:3@3-2:1@4\nin 2:1@4-2:3@11\n"
                   "in 2:3@11-2:4@12\nin 2:4@12-2:5@13\nin 2:5@13-2:5@13\n");
        // a mark counts for the offset, but not for the column
        checkScan (mark + "ab", "in 1:1@3-1:3@5\nin 1:3@5-1:3@5\n");
        checkScan (mark, "in 1:1@3-1:1@3\n");
        checkScan ("", "in 1:1@0-1:1@0\n");
        // only the first one is a mark; anywhere else it is a character
        checkScan (mark + mark + "a", "in 1:1@3-1:2@6\nin 1:2@6-1:3@7\nin 1:3@7-1:3@7\n");
        checkScan ("a" + mark, "in 1:1@0-1:2@1\nin 1:2@1-1:3@4\nin 1:3@4-1:3@4\n");
        // it starts like a mark, but is another character, U+FEFE and U+F000
        checkScan ("\xEF\xBB\xBE", "in 1:1@0-1:2@3\nin 1:2@3-1:2@3\n");
        checkScan ("\xEF\x80\x80"
                   "a",
                   "in 1:1@0-1:2@3\nin 1:2@3-1:3@4\nin 1:3@4-1:3@4\n");

        // yyResetBuffer () drops two bytes that are not part of a character
        check ("dropped bytes", scan ("!\x80\x80x", 3, true), "in 1:1@0-1:2@1\n"
                                                              "in 1:4@3-1:5@4\n"
                                                              "in 1:5@4-1:5@4\n");

        // the buffer ends in the middle of a character, which is one column all the same; the "!" has
        // one byte of the buffer, and what follows it is dropped
        for (bool memory : {false, true})
        {
            for (std::size_t size : {1, 2, 3, 4, 5, 6})
            {
                const std::string what = " with buffer " + std::to_string (size) +
                                         (memory ? " from memory" : "");
                const std::string x = "in 1:3@5-1:4@6\nin 1:4@6-1:4@6\n";
                check ("cut 4 bytes" + what, scan ("!\xF0\x9F\x98\x80x", size, memory),
                       "in 1:1@0-1:2@1\n" + (size < 5   ? "in 1:2@1-1:3@5\n" + x
                                             : size < 6 ? x
                                                        : "in 1:4@6-1:4@6\n"));
                // the first "!" drops the second one too, since the lexer looks at least one byte
                // ahead, and all of the character from a buffer of 4 bytes on
                check ("cut after a dropped byte" + what, scan ("!!\xC3\xA9\n", size, memory),
                       "in 1:1@0-1:2@1\n" +
                           std::string (size < 4    ? "in 1:3@2-1:4@4\nin 1:4@4-2:1@5\n"
                                        : size == 4 ? "in 1:4@4-2:1@5\n"
                                                    : "") +
                           "in 2:1@5-2:1@5\n");
                // the bytes of the old input are gone with it
                const std::string fresh = "new 1:1@0-1:2@2\nnew 1:2@2-1:3@3\nnew 1:3@3-1:3@3\n";
                check ("new input" + what, scan ("#\xE4\xB8\xAD", size, memory),
                       "in 1:1@0-1:2@1\n" + fresh);
                check ("new input first" + what, scan ("%\xE4\xB8\xAD", size, memory),
                       "in 1:1@0-1:2@1\n" + fresh);
                // yyReset () starts at the character, or after it
                check ("yyReset ()" + what, scan ("~\xE4\xB8\xADx", size, memory),
                       "in 1:1@0-1:2@1\n" +
                           std::string (size < 4    ? "in 1:1@0-1:2@3\nin 1:2@3-1:3@4\n"
                                                      "in 1:3@4-1:3@4\n"
                                        : size == 4 ? "in 1:1@0-1:2@1\nin 1:2@1-1:2@1\n"
                                                    : "in 1:1@0-1:1@0\n"));
            }
        }

        // an included input has its own mark; "zb" goes on after it
        checkScan (mark + "a@b", "in 1:1@3-1:2@4\nin 1:2@4-1:3@5\ninner 1:1@3-1:2@5\n"
                                 "inner 1:2@5-1:4@6\nin 1:4@6-1:4@6\n");
        {
            // the first input is not read until after the second one
            Utf8Pos lexer;
            lexer.yySetInput (std::string_view ("\xEF\xBB\xBF\n"), "in");
            lexer.yyPushInput (std::string_view ("\xEF\xBB\xBF "), "inner");
            lexer.yyLex ();
            check ("pushed before the first read", lexer.m_out,
                   "inner 1:1@3-1:2@4\nin 1:1@3-2:1@4\nin 2:1@4-2:1@4\n");
        }
        {
            // yyReset () does not rewind the input, but nothing was read from it yet
            Utf8Pos lexer;
            lexer.yySetInput (std::string_view ("\xEF\xBB\xBF"
                                                "a"),
                              "in");
            lexer.yyReset ();
            lexer.yyLex ();
            check ("reset", lexer.m_out, "in 1:1@3-1:2@4\nin 1:2@4-1:2@4\n");
        }
    }

    /** An input that throws once, at each place, also in the middle of a byte order mark. */
    static void
    errors ()
    {
        for (const std::string& text :
             {std::string ("\xEF\xBB\xBF"
                           "a\xC3\xA9\xE9z"),
              std::string ("\xEF\xBB"
                           "a"),
              std::string ("\xEF\xBB\xBE")})
        {
            for (int failAt = -1; failAt <= static_cast<int> (text.size ()); ++failAt)
            {
                Utf8Pos lexer;
                FailingBuffer buffer (text, failAt);
                std::istream in (&buffer);
                lexer.yySetInput (in, "in");
                int thrown = 0;
                for (bool done = false; !done;)
                {
                    try
                    {
                        lexer.yyLex ();
                        done = true;
                    }
                    catch (const std::runtime_error&)
                    {
                        ++thrown;
                    }
                }
                check ("exceptions", std::to_string (thrown), failAt < 0 ? "0" : "1");
                check (hex (text) + "failing at " + std::to_string (failAt), lexer.m_out,
                       expected (text));
            }
        }
    }

    /**
     * The length of the character at a place, or 0 if there is none: the table of well-formed
     * UTF-8 byte sequences in the Unicode standard.
     */
    static std::size_t
    charLength (const std::string& text, std::size_t at)
    {
        struct Form
        {
            int first, last, secondFirst, secondLast;
            std::size_t length;
        };
        static constexpr Form forms[] = {
            {0x00, 0x7F, 0, 0, 1},       {0xC2, 0xDF, 0x80, 0xBF, 2}, {0xE0, 0xE0, 0xA0, 0xBF, 3},
            {0xE1, 0xEC, 0x80, 0xBF, 3}, {0xED, 0xED, 0x80, 0x9F, 3}, {0xEE, 0xEF, 0x80, 0xBF, 3},
            {0xF0, 0xF0, 0x90, 0xBF, 4}, {0xF1, 0xF3, 0x80, 0xBF, 4}, {0xF4, 0xF4, 0x80, 0x8F, 4}};
        auto byte = [&] (std::size_t i)
        { return i < text.size () ? static_cast<unsigned char> (text[i]) : -1; };
        for (const Form& form : forms)
        {
            if (byte (at) >= form.first && byte (at) <= form.last)
            {
                bool ok = form.length == 1 || (byte (at + 1) >= form.secondFirst &&
                                               byte (at + 1) <= form.secondLast);
                for (std::size_t i = 2; i < form.length; ++i)
                {
                    ok = ok && byte (at + i) >= 0x80 && byte (at + i) <= 0xBF;
                }
                return ok ? form.length : 0;
            }
        }
        return 0;
    }

    /** What the lexer says about a text without "@", if "!" drops nothing. */
    static std::string
    expected (const std::string& text)
    {
        std::string r;
        std::size_t line = 1;
        std::size_t column = 1;
        std::size_t at = text.compare (0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
        auto place = [&] ()
        {
            return std::to_string (line) + ":" + std::to_string (column) + "@" +
                   std::to_string (at);
        };
        while (at < text.size ())
        {
            std::size_t length = charLength (text, at);
            if (length == 0)
            {
                // the default rule takes this byte
                ++at;
                ++column;
                continue;
            }
            r += "in " + place () + "-";
            const bool wide = length > 1;
            const bool letter = text[at] >= 'a' && text[at] <= 'z';
            do
            {
                const bool newLine = text[at] == '\n';
                at += length;
                line += newLine ? 1 : 0;
                column = newLine ? 1 : column + 1;
                length = at < text.size () ? charLength (text, at) : 0;
            } while ((wide && length > 1) ||
                     (letter && length == 1 && text[at] >= 'a' && text[at] <= 'z'));
            r += place () + "\n";
        }
        return r + "in " + place () + "-" + place () + "\n";
    }

    static void
    random ()
    {
        // the first and the last character of each length, those around the surrogates, and bytes
        // that are not a character: too long, a surrogate, above U+10FFFF, cut off, or never used
        const std::vector<std::string> pieces = {
            "a", "zz", "\n", " ", std::string (1, '\0'), "\x7F", "\xC2\x80", "\xDF\xBF",
            "\xE0\xA0\x80", "\xED\x9F\xBF", "\xEE\x80\x80", "\xEF\xBF\xBF", "\xF0\x90\x80\x80",
            "\xF4\x8F\xBF\xBF", "\xEF\xBB\xBF", "\xC0\x80", "\xC1\xBF", "\xE0\x9F\xBF",
            "\xED\xA0\x80", "\xED\xBF\xBF", "\xF0\x8F\xBF\xBF", "\xF4\x90\x80\x80", "\xF5", "\xFF",
            "\x80", "\xBF", "\xC3", "\xE4", "\xE4\xB8", "\xF0\x9F", "\xF0\x9F\x98", "\xEF", "\xBB"};
        std::mt19937 random (266);
        for (int i = 0; i < 3000; ++i)
        {
            std::string text = random () % 4 == 0 ? "\xEF\xBB\xBF" : "";
            for (std::size_t n = random () % 10; n > 0; --n)
            {
                text += pieces[random () % pieces.size ()];
            }
            checkScan (text, expected (text));
        }
        // yyResetBuffer () drops all of a text, so the end of the input comes next
        for (int i = 0; i < 1000; ++i)
        {
            std::string text = "!";
            for (std::size_t n = random () % 10; n > 0; --n)
            {
                text += pieces[random () % pieces.size ()];
            }
            const std::string all = expected (text);
            check (hex (text) + "dropped", scan (text, 0, true),
                   "in 1:1@0-1:2@1\n" + all.substr (all.rfind ("in ")));
        }
        // a long one, which goes over the end of the buffer many times
        std::string text;
        for (int i = 0; i < 20000; ++i)
        {
            text += pieces[random () % pieces.size ()];
        }
        checkScan (text, expected (text));
    }

    std::string m_out;
    static inline bool s_failed = false;
};
