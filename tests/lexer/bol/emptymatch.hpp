// CookCC's LexerEmptyMatchTest: a token with no text leaves the next one where it was, so ^ matches
// there as it did before. A # is matched in two steps, the letters before it, which can be none,
// and then the # itself. "<name>" includes a text, and the <<EOF>> action goes back.

#include "emptymatch_lexer.hpp"
#include "run_input.hpp"

#include <map>
#include <string>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = EmptyMatchLexer, output = "emptymatch_lexer.hpp", line_mode = true)]]
EmptyMatch : public EmptyMatchLexer<EmptyMatch>
{
public:
    [[cookcc::lex (R"("<"[a-z]+">")")]]
    void include ()
    {
        static const std::map<std::string, std::string> texts = {
            {"line", "1\n"}, {"open", "1\n1"}, {"empty", ""}, {"notbol", "!\n"},
            {"nested", "<line>"}};
        add ("PUSH");
        std::string name (yyText ().substr (1, yyLength () - 2));
        yyPushInput (std::string_view (texts.at (name)));
    }

    [[cookcc::lex ("[a-z]*/#")]]
    void head ()
    {
        add ("HEAD:" + std::to_string (yyLength ()));
        yyBegin (HASH);
    }

    [[cookcc::lex (R"(!\n)")]]
    void notBOL ()
    {
        add ("NOTBOL");
        yySetBOL (false);
    }

    [[cookcc::lex (R"("?"/#)")]]
    void less ()
    {
        add ("LESS");
        yyLess (0);
        yyBegin (HASH2);
    }

    [[cookcc::lex (R"(\n)")]]
    void newLine () { add ("NL"); }

    [[cookcc::lex (".")]]
    void other () { add (std::string (yyText ())); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        if (yyInputStackSize () == 0)
        {
            add ("EOF:" + std::to_string (yyGetLineNumber ()));
            return 0;
        }
        add ("POP");
        yyPopInput ();
        return 1;
    }

    [[cookcc::lex ("^#", state = "HASH")]]
    void hashAtBOL () { found ("BOL"); }

    [[cookcc::lex ("#", state = "HASH")]]
    void hash () { found ("MID"); }

    [[cookcc::lex (R"(^"?")", state = "HASH2")]]
    void questionAtBOL () { found ("BOL?"); }

    [[cookcc::lex (R"("?")", state = "HASH2")]]
    void question () { found ("MID?"); }

    static int testMain (int, char**)
    {
        // trailing context after nothing
        for (const char* input : {"#x", "x\n#xyz", "\n\n#\n#", "1#", "\n1##", "ab#", "\nab#"})
        {
            runInput<EmptyMatch> (input);
        }
        // yySetBOL (false) in the action before
        runInput<EmptyMatch> ("!\n#");
        runInput<EmptyMatch> ("!\n#\n#");
        // yyLess (0)
        for (const char* input : {"?#", "\n?#", "1?#", "!\n?#", "1\n#\n?#\n"})
        {
            runInput<EmptyMatch> (input);
        }
        // yyPopInput () in the <<EOF>> action
        for (const char* input :
             {"<line>#\n", "<open>#", "<empty>#", "\n<empty>#", "<notbol>#", "<nested>#"})
        {
            runInput<EmptyMatch> (input);
        }
        return 0;
    }

    std::string out;

private:
    void add (const std::string& text) { out += " " + text; }

    void found (const char* text)
    {
        add (text);
        yyBegin (INITIAL);
    }
};
