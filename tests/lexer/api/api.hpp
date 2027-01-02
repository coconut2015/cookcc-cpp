// The members of the generated lexer that CookCC's tests do not reach: errors from yyLess (),
// yyPopInput (), yyPopLexerState () and yySetBufferSize (), and the state stack. Not from CookCC:
// api.output was checked by hand.

#include "api_lexer.hpp"

#include <iostream>
#include <stdexcept>

class [[cookcc::option (base = ApiLexer, output = "api_lexer.hpp")]]
Api : public ApiLexer<Api>
{
public:
    [[cookcc::lex ("[a-z]+")]]
    void word ()
    {
        std::cout << "word " << yyText () << "\n";
        if (m_first)
        {
            m_first = false;
            tryCall ("yyLess (6)", [this] { yyLess (6); });
            yyLess (2);
            std::cout << "yyLess (2): " << yyText () << ", length " << yyLength () << "\n";
            tryCall ("yySetBufferSize (1)", [this] { yySetBufferSize (1); });
            tryCall ("yyPopInput ()", [this] { yyPopInput (); });
            tryCall ("yyPopLexerState ()", [this] { yyPopLexerState (); });
            yyPushLexerState (PUSHED);
        }
    }

    [[cookcc::lex ("[a-z]+", state = "PUSHED")]]
    void wordInPushed ()
    {
        std::cout << "in PUSHED: " << yyText () << "\n";
        yyPopLexerState ();
    }

    [[cookcc::lex (R"(.|\n)", state = "INITIAL,PUSHED")]]
    void other () {}

    [[cookcc::lex ("<<EOF>>", state = "INITIAL,PUSHED")]]
    int eof () { return 0; }

private:
    template <class F>
    static void tryCall (const char* name, F f)
    {
        try
        {
            f ();
            std::cout << name << ": no exception\n";
        }
        catch (const std::out_of_range& ex)
        {
            std::cout << name << ": out_of_range: " << ex.what () << "\n";
        }
        catch (const std::logic_error& ex)
        {
            std::cout << name << ": logic_error: " << ex.what () << "\n";
        }
    }

    bool m_first = true;
};
