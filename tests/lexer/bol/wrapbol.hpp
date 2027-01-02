// CookCC's LexerWrapBOLTest: yySetBOL () in yyWrap () is for the first token after the switch,
// although the lexer can call yyWrap () earlier, while it looks past a token. "<mode name>"
// includes a text and calls yySetBOL (true), or not with the mode "plain". At its end, yyWrap ()
// goes back and calls yySetBOL (false) for the mode "mid", yySetBOL (true) for "nl", and nothing
// for the others. A number looks ahead for more text and can leave it.

#include "run_input.hpp"
#include "wrapbol_lexer.hpp"

#include <map>
#include <string>
#include <vector>

#define GRAMMAR_HAS_MAIN

class [[cookcc::option (base = WrapBolLexer, output = "wrapbol_lexer.hpp", yywrap = true)]]
WrapBol : public WrapBolLexer<WrapBol>
{
public:
    [[cookcc::lex (R"("<"[a-z]+\ [a-z]+">")")]]
    void include ()
    {
        static const std::map<std::string, std::string> texts = {
            {"one", "#one\n"},     {"open", "#one"},           {"empty", ""},
            {"in", "#in\n"},       {"out", "<mid in>#out\n"},  {"ab", "ab"},
            {"left", "1#in"},      {"leftnl", "1#in\n"},       {"less", "%#in"},
            {"part", "1#i"},       {"twomid", "1<mid one>#in"}, {"twonl", "1<nl one>#in"},
            {"endmid", "1<mid one>"}, {"endnl", "1<nl one>"},  {"set", "@"},
            {"leftset", "1@"},     {"across", "@a"},           {"reset", "1!#in"}};
        std::string text (yyText ());
        std::size_t space = text.find (' ');
        std::string mode = text.substr (1, space - 1);
        m_modes.push_back (mode);
        std::string name = text.substr (space + 1, text.size () - space - 2);
        yyPushInput (std::string_view (texts.at (name)));
        if (mode != "plain")
        {
            yySetBOL (true);
        }
    }

    [[cookcc::lex ("^#[a-z]+")]]
    void hashAtBOL () { add ("BOL"); }

    [[cookcc::lex ("#[a-z]+")]]
    void hash () { add ("MID"); }

    [[cookcc::lex (R"([0-9]+(#[a-z]+";"|"<"[^>\n]+">"#[a-z]+";"|"!"#[a-z]+";")?)")]]
    void number () { add ("NUM"); }

    [[cookcc::lex (R"("%"#[a-z]+)")]]
    void less ()
    {
        yyLess (1);
        add ("LESS");
    }

    [[cookcc::lex (R"("@"[a-z]*)")]]
    void set ()
    {
        add ("SETBOL");
        yySetBOL (true);
    }

    [[cookcc::lex (R"("!")")]]
    void dropRest ()
    {
        add ("RESET");
        yyResetBuffer ();
    }

    [[cookcc::lex ("[a-z]+")]]
    void word () { add ("WORD"); }

    [[cookcc::lex (R"(\n)")]]
    void newLine () { out += " NL"; }

    [[cookcc::lex (".")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        out += " EOF";
        return 0;
    }

    bool yyWrap ()
    {
        if (yyInputStackSize () == 0)
        {
            return true;
        }
        yyPopInput ();
        std::string mode = m_modes.back ();
        m_modes.pop_back ();
        if (mode == "mid" || mode == "nl")
        {
            yySetBOL (mode == "nl");
        }
        return false;
    }

    static int testMain (int, char**)
    {
        for (const char* input :
             {"<mid one>#two\n", "<nl one>#two\n", "<mid open>#two", "<nl open>#two",
              "<mid empty>#two\n", "a<nl empty>#two\n", "<nl out>#main", "<plain one>#two\n",
              "<keep one>#two\n", "<nl ab>cd#x", "<mid ab>cd#x"})
        {
            runInput<WrapBol> (input);
        }
        for (const char* rest : {"left>#two", "leftnl>#two", "less>#two", "part>n;#two",
                                 "twomid>#two", "twonl>#two", "endmid>#two", "endnl>#two",
                                 "set>#two", "leftset>#two", "across>b#two"})
        {
            runInput<WrapBol> (std::string ("<nl ") + rest);
            runInput<WrapBol> (std::string ("<mid ") + rest);
        }
        // yyResetBuffer () drops what is in the buffer, so its size does matter here
        for (const char* input : {"<nl reset>#two", "<mid reset>#two"})
        {
            WrapBol lexer;
            lexer.yySetInput (std::string_view (input));
            lexer.yyLex ();
            std::cout << input << " ->" << lexer.out << "\n";
        }
        return 0;
    }

    std::string out;

private:
    void add (const std::string& name) { out += " " + name + ":" + std::string (yyText ()); }

    std::vector<std::string> m_modes;
};
