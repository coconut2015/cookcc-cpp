#include "state_names_parser.hpp"

class [[cookcc::option (base = StateParser, output = "state_names_parser.hpp")]]
StateNames : public StateParser<StateNames>
{
public:
    // names that the generated class can have
    [[cookcc::lex (R"(.|\n)", state = "INITIAL line string value YYINITIAL yes token yyGetCapturedTerminals echo reset string_view")]]
    [[cookcc::lex ("<<EOF>>", state = "INITIAL line string value YYINITIAL yes token yyGetCapturedTerminals echo reset string_view", token = $)]]
    void good ();

    // its data is called yy_scan0
    [[cookcc::lex ("(?<name>[a-z]+)=[0-9]+")]]
    void group ();

    [[cookcc::lex (R"(.|\n)", state = "class")]]
    [[cookcc::lex ("<<EOF>>", state = "class", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "not")]]
    [[cookcc::lex ("<<EOF>>", state = "not", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "int")]]
    [[cookcc::lex ("<<EOF>>", state = "int", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "yyEcho")]]
    [[cookcc::lex ("<<EOF>>", state = "yyEcho", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "yyReset")]]
    [[cookcc::lex ("<<EOF>>", state = "yyReset", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "yy_scan0")]]
    [[cookcc::lex ("<<EOF>>", state = "yy_scan0", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "yyText")]]
    [[cookcc::lex ("<<EOF>>", state = "yyText", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "YYInput")]]
    [[cookcc::lex ("<<EOF>>", state = "YYInput", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "m_yyBOL")]]
    [[cookcc::lex ("<<EOF>>", state = "m_yyBOL", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "yy_states")]]
    [[cookcc::lex ("<<EOF>>", state = "yy_states", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "StateParser")]]
    [[cookcc::lex ("<<EOF>>", state = "StateParser", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "Derived")]]
    [[cookcc::lex ("<<EOF>>", state = "Derived", token = $)]]
    [[cookcc::lex (R"(.|\n)", state = "yyGetLineNumber")]]
    [[cookcc::lex ("<<EOF>>", state = "yyGetLineNumber", token = $)]]
    void bad ();
};
