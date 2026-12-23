// CookCC's LexerStateTest: what setBOL () and yyLess () in an action mean for the next token, for
// yyLength () and for the line number.

#include "run_input.hpp"
#include "setbol_lexer.hpp"

#include <stdexcept>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = SetBolLexer, output = "setbol_lexer.hpp", line_mode = true)]]
SetBol : public SetBolLexer<SetBol>
{
public:
    [[cookcc::lex ("^x")]]
    void xAtBOL () { add ("BOL"); }

    [[cookcc::lex ("x")]]
    void x () { add ("MID"); }

    // setBOL () decides, also when the token ends with a new line
    [[cookcc::lex (R"(\\\n)")]]
    void join ()
    {
        setBOL (false);
        add ("JOIN");
    }

    [[cookcc::lex (R"(";")")]]
    void next ()
    {
        setBOL (true);
        add ("NEXT");
    }

    // the same, and the action returns
    [[cookcc::lex (R"("~"\n)")]]
    int joinAndReturn ()
    {
        setBOL (false);
        add ("JOIN");
        return 1;
    }

    // before and after yyLess ()
    [[cookcc::lex ("1x")]]
    void setLess ()
    {
        setBOL (true);
        yyLess (1);
        add ("SETLESS");
    }

    [[cookcc::lex ("2x")]]
    void lessSet ()
    {
        yyLess (1);
        setBOL (true);
        add ("LESSSET");
    }

    [[cookcc::lex (R"(3\n)")]]
    void lessAll ()
    {
        setBOL (false);
        yyLess (2);
        add ("ALL");
    }

    // the new line that yyLess () gives back counts once
    [[cookcc::lex (R"(4\n)")]]
    void lessNewLine ()
    {
        yyLess (1);
        add ("NONL");
    }

    [[cookcc::lex ("[5-9]{3}")]]
    void lessTwice ()
    {
        yyLess (2);
        yyLess (1);
        add ("DIGITS");
    }

    // yyLess (0), then the same place in another state
    [[cookcc::lex ("a")]]
    void again ()
    {
        yyLess (0);
        add ("LESS");
        begin (S);
    }

    [[cookcc::lex ("^a", state = "S")]]
    void aAtBOL ()
    {
        add ("BOL");
        begin (INITIAL);
    }

    [[cookcc::lex ("a", state = "S")]]
    void a ()
    {
        add ("MID");
        begin (INITIAL);
    }

    // an action that throws does not lose the new line
    [[cookcc::lex (R"("&"\n)")]]
    void fail ()
    {
        add ("THROW");
        throw std::runtime_error ("stop");
    }

    [[cookcc::lex (R"(\n)")]]
    void newLine () { add ("NL"); }

    [[cookcc::lex (".")]]
    void other () { add ("CHAR"); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    static int testMain (int, char**)
    {
        for (const char* input :
             {"xx\nx", "\\\nx\nx", ";xx", "~\nx\nx", "1x", "2x", "3\nx", "4\nx", "567", "a", "\na",
              "aa", "\\\na", "~\na", "4\na"})
        {
            runInput<SetBol> (input);
        }

        // before the first token
        SetBol first;
        first.setBOL (false);
        first.setInput (std::string_view ("x\nx"));
        first.yyLex ();
        std::cout << "setBOL (false) first ->" << first.out << "\n";

        // after a token that was returned
        SetBol between;
        between.setInput (std::string_view ("~\nx"));
        between.yyLex ();
        between.setBOL (true);
        between.yyLex ();
        std::cout << "setBOL (true) between ->" << between.out << "\n";

        SetBol thrown;
        thrown.setInput (std::string_view ("&\nxx"));
        try
        {
            thrown.yyLex ();
        }
        catch (const std::runtime_error&)
        {
            thrown.yyLex ();
        }
        std::cout << "exception ->" << thrown.out << "\n";
        return 0;
    }

    std::string out;

private:
    // the name, the line and the length of the token
    void add (const std::string& name)
    {
        out += " " + name + ":" + std::to_string (getLineNumber ()) + ":" +
               std::to_string (yyLength ());
    }
};
