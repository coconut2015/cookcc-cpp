// Values are made anew for each symbol, and never assigned over the value of another one, since an
// assignment can write to what the other one refers to. A value that can only be copied is gone
// after a shift, and a token or a nonterminal is not kept if its value cannot be moved. Not from
// CookCC: writethrough.output was worked out by hand.

#include "writethrough_parser.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

#define GRAMMAR_HAS_MAIN

// assigns to what it refers to, as std::tuple<int&> does, and is copied when it is moved
struct Ref
{
    explicit Ref (int& t) : target (t) { ++live; }
    Ref (const Ref& other) : target (other.target)
    {
        if (target == bad && --copies == 0)
        {
            throw std::runtime_error ("no copy of " + std::to_string (target));
        }
        ++live;
    }
    Ref& operator= (const Ref& other)
    {
        target = other.target;
        return *this;
    }
    ~Ref () { --live; }

    int& target;
    static inline int live = 0;
    // the number whose copy throws, and which copy of it
    static inline int bad = 0;
    static inline int copies = 0;
};

class
[[cookcc::option (base = WriteThroughParser, output = "writethrough_parser.hpp", start = all)]]
WriteThrough : public WriteThroughParser<WriteThrough>
{
public:
    enum class [[cookcc::tokens]]
    Token { WORD };

    [[cookcc::lex ("[a-z]", token = WORD)]]
    Ref word () { return Ref (m_values[m_next++]); }

    [[cookcc::lex (";")]]
    int semicolon ()
    {
        std::cout << "live " << Ref::live << "\n";
        return ';';
    }

    [[cookcc::lex ("[ \n]+")]]
    void space () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (all, "")]]
    void all () {}

    [[cookcc::rule (all, "all pair ';'", args = 2)]]
    void all (const Ref& pair)
    {
        std::cout << "pair " << pair.target << ", values";
        for (int value : m_values)
        {
            std::cout << " " << value;
        }
        std::cout << "\n";
    }

    [[cookcc::rule (pair, "WORD WORD", args = (1, 2))]]
    Ref pair (const Ref& a, const Ref& b)
    {
        std::cout << a.target << " " << b.target << "\n";
        return Ref (m_pair);
    }

    bool yyParseError (int)
    {
        std::cout << "syntax error\n";
        return true;
    }

    void parse ()
    {
        try
        {
            int result = yyParse ();
            std::cout << "result " << result << "\n";
        }
        catch (const std::runtime_error& ex)
        {
            std::cout << ex.what () << "\n";
        }
    }

    static int testMain (int, char**)
    {
        {
            WriteThrough parser;
            parser.yySetInput (std::string_view ("a b; c d; e f g;"));
            // the lexer makes the first copy, and the parser the second one
            Ref::bad = 5;
            Ref::copies = 2;
            parser.parse ();
            // goes on after the token that was lost
            parser.parse ();
        }
        std::cout << "live " << Ref::live << "\n";
        {
            WriteThrough parser;
            parser.yySetInput (std::string_view ("a b;"));
            Ref::bad = 100;
            Ref::copies = 2;
            parser.parse ();
            // the pair is lost, so the semicolon is an error
            parser.parse ();
        }
        std::cout << "live " << Ref::live << "\n";
        return 0;
    }

private:
    int m_values[7] = {1, 2, 3, 4, 5, 6, 7};
    int m_next = 0;
    int m_pair = 100;
};
