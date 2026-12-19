// CookCC tests/java/lexer/c/c.xcc, the lexer of an ANSI C grammar: keywords, constants and
// operators returned as tokens. c_java.xcc is the same lexer for CookCC's Java output, with a
// main () that prints the tokens; c.output is what it printed for test.input.

#include "c_lexer.hpp"
#include "../driver_input.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <variant>

class [[cookcc::option (base = CLexerBase, output = "c_lexer.hpp",
                        lexer_table = "ecs")]] CLexer : public CLexerBase<CLexer>
{
public:
    // in the order of c.xcc, so that CookCC numbers them the same way; c.xcc also has character
    // tokens in them for the precedence of its parser
    enum class [[cookcc::tokens]] Token
    {
        CASE, DEFAULT, IF, ELSE, SWITCH, WHILE, DO, FOR, GOTO, CONTINUE, BREAK, RETURN, STRUCT,
        UNION, ENUM, ELIPSIS, RANGE, TYPE_NAME, CHAR, SHORT, INT, LONG, SIGNED, UNSIGNED, FLOAT,
        DOUBLE, CONST, VOLATILE, VOID, IDENTIFIER, CONSTANT, STRING_LITERAL, SIZEOF, TYPEDEF,
        EXTERN, STATIC, AUTO, REGISTER, SUB_ASSIGN, LEFT_ASSIGN, RIGHT_ASSIGN, AND_ASSIGN,
        XOR_ASSIGN, OR_ASSIGN, MUL_ASSIGN, DIV_ASSIGN, MOD_ASSIGN, ADD_ASSIGN, OR_OP, AND_OP,
        EQ_OP, NE_OP, LEFT_OP, RIGHT_OP, LE_OP, GE_OP, PTR_OP, INC_OP, DEC_OP
    };

    [[cookcc::shortcut (D, "[0-9]")]]
    [[cookcc::shortcut (L, "[a-zA-Z_]")]]
    [[cookcc::shortcut (H, "[a-fA-F0-9]")]]
    [[cookcc::shortcut (E, "[Ee][+-]?{D}+")]]
    [[cookcc::shortcut (FS, "(f|F|l|L)")]]
    [[cookcc::shortcut (IS, "(u|U|l|L)*")]]
    [[cookcc::lex (R"("/*")")]]
    void startComment ()
    {
        count ();
        begin (BLOCKCOMMENT);
    }

    [[cookcc::lex (R"("auto")", token = AUTO)]]
    [[cookcc::lex (R"("break")", token = BREAK)]]
    [[cookcc::lex (R"("case")", token = CASE)]]
    [[cookcc::lex (R"("char")", token = CHAR)]]
    [[cookcc::lex (R"("const")", token = CONST)]]
    [[cookcc::lex (R"("continue")", token = CONTINUE)]]
    [[cookcc::lex (R"("default")", token = DEFAULT)]]
    [[cookcc::lex (R"("do")", token = DO)]]
    [[cookcc::lex (R"("double")", token = DOUBLE)]]
    [[cookcc::lex (R"("else")", token = ELSE)]]
    [[cookcc::lex (R"("enum")", token = ENUM)]]
    [[cookcc::lex (R"("extern")", token = EXTERN)]]
    [[cookcc::lex (R"("float")", token = FLOAT)]]
    [[cookcc::lex (R"("for")", token = FOR)]]
    [[cookcc::lex (R"("goto")", token = GOTO)]]
    [[cookcc::lex (R"("if")", token = IF)]]
    [[cookcc::lex (R"("int")", token = INT)]]
    [[cookcc::lex (R"("long")", token = LONG)]]
    [[cookcc::lex (R"("register")", token = REGISTER)]]
    [[cookcc::lex (R"("return")", token = RETURN)]]
    [[cookcc::lex (R"("short")", token = SHORT)]]
    [[cookcc::lex (R"("signed")", token = SIGNED)]]
    [[cookcc::lex (R"("sizeof")", token = SIZEOF)]]
    [[cookcc::lex (R"("static")", token = STATIC)]]
    [[cookcc::lex (R"("struct")", token = STRUCT)]]
    [[cookcc::lex (R"("switch")", token = SWITCH)]]
    [[cookcc::lex (R"("typedef")", token = TYPEDEF)]]
    [[cookcc::lex (R"("union")", token = UNION)]]
    [[cookcc::lex (R"("unsigned")", token = UNSIGNED)]]
    [[cookcc::lex (R"("void")", token = VOID)]]
    [[cookcc::lex (R"("volatile")", token = VOLATILE)]]
    [[cookcc::lex (R"("while")", token = WHILE)]]
    void keyword () { count (); }

    [[cookcc::lex ("{L}({L}|{D})*")]]
    Token checkType ()
    {
        count ();
        return Token::IDENTIFIER;
    }

    [[cookcc::lex (R"(0[xX]{H}+{IS}?)", token = CONSTANT)]]
    [[cookcc::lex (R"(0{D}+{IS}?)", token = CONSTANT)]]
    [[cookcc::lex (R"({D}+{IS}?)", token = CONSTANT)]]
    [[cookcc::lex (R"({D}+{E}{FS}?)", token = CONSTANT)]]
    [[cookcc::lex (R"({D}*"."{D}+({E})?{FS}?)", token = CONSTANT)]]
    [[cookcc::lex (R"({D}+"."{D}*({E})?{FS}?)", token = CONSTANT)]]
    std::string constant ()
    {
        count ();
        return std::string (yyText ());
    }

    [[cookcc::lex (R"(">>=")", token = RIGHT_ASSIGN)]]
    [[cookcc::lex (R"("<<=")", token = LEFT_ASSIGN)]]
    [[cookcc::lex (R"("+=")", token = ADD_ASSIGN)]]
    [[cookcc::lex (R"("-=")", token = SUB_ASSIGN)]]
    [[cookcc::lex (R"("*=")", token = MUL_ASSIGN)]]
    [[cookcc::lex (R"("/=")", token = DIV_ASSIGN)]]
    [[cookcc::lex (R"("%=")", token = MOD_ASSIGN)]]
    [[cookcc::lex (R"("&=")", token = AND_ASSIGN)]]
    [[cookcc::lex (R"("^=")", token = XOR_ASSIGN)]]
    [[cookcc::lex (R"("|=")", token = OR_ASSIGN)]]
    [[cookcc::lex (R"(">>")", token = RIGHT_OP)]]
    [[cookcc::lex (R"("<<")", token = LEFT_OP)]]
    [[cookcc::lex (R"("++")", token = INC_OP)]]
    [[cookcc::lex (R"("--")", token = DEC_OP)]]
    [[cookcc::lex (R"("->")", token = PTR_OP)]]
    [[cookcc::lex (R"("&&")", token = AND_OP)]]
    [[cookcc::lex (R"("||")", token = OR_OP)]]
    [[cookcc::lex (R"("<=")", token = LE_OP)]]
    [[cookcc::lex (R"(">=")", token = GE_OP)]]
    [[cookcc::lex (R"("==")", token = EQ_OP)]]
    [[cookcc::lex (R"("!=")", token = NE_OP)]]
    void op () { count (); }

    [[cookcc::lex (R"(";")", token = ';')]]
    [[cookcc::lex (R"("{")", token = '{')]]
    [[cookcc::lex (R"("}")", token = '}')]]
    [[cookcc::lex (R"(",")", token = ',')]]
    [[cookcc::lex (R"(":")", token = ':')]]
    [[cookcc::lex (R"("(")", token = '(')]]
    [[cookcc::lex (R"p(")")p", token = ')')]]
    [[cookcc::lex (R"("[")", token = '[')]]
    [[cookcc::lex (R"("]")", token = ']')]]
    [[cookcc::lex (R"(".")", token = '.')]]
    [[cookcc::lex (R"("&")", token = '&')]]
    [[cookcc::lex (R"("!")", token = '!')]]
    [[cookcc::lex (R"("~")", token = '~')]]
    [[cookcc::lex (R"("-")", token = '-')]]
    [[cookcc::lex (R"("+")", token = '+')]]
    [[cookcc::lex (R"("*")", token = '*')]]
    [[cookcc::lex (R"("/")", token = '/')]]
    [[cookcc::lex (R"("%")", token = '%')]]
    [[cookcc::lex (R"("<")", token = '<')]]
    [[cookcc::lex (R"(">")", token = '>')]]
    [[cookcc::lex (R"("|")", token = '|')]]
    void punctuation () { count (); }

    [[cookcc::lex (R"("?")")]]
    int question ()
    {
        count ();
        return '?';
    }

    [[cookcc::lex ("[ \t\v\n\f]")]]
    void space () { count (); }

    [[cookcc::lex (".")]]
    void invalid () { throw std::runtime_error ("Invalid character: " + std::string (yyText ())); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    [[cookcc::lex (R"([*]*"*/")", state = "BLOCKCOMMENT")]]
    void endComment ()
    {
        count ();
        begin (INITIAL);
    }

    [[cookcc::lex ("[^*]+", state = "BLOCKCOMMENT")]]
    [[cookcc::lex (".", state = "BLOCKCOMMENT")]]
    void comment () { count (); }

    [[cookcc::lex ("<<EOF>>", state = "BLOCKCOMMENT")]]
    void unclosed () { throw std::runtime_error ("Unclosed block comment"); }

    void count ()
    {
        for (char ch : yyText ())
        {
            if (ch == '\n')
            {
                m_column = 0;
            }
            else if (ch == '\t')
            {
                m_column += 8 - (m_column % 8);
            }
            else
            {
                ++m_column;
            }
        }
        echo ();
    }

    // prints the tokens as c_java.xcc does; checks the value of each constant
    static int testMain (int argc, char** argv)
    {
        DriverInput input (argc, argv);
        CLexer lexer;
        input.setUp (lexer);
        for (int token; (token = lexer.yyLex ()) != 0;)
        {
            std::cout << "[" << token << "]";
            if (token == yyTokenValue (Token::CONSTANT) &&
                std::get<std::string> (lexer.yyValue ()) != lexer.yyText ())
            {
                std::cout << "[wrong value]";
            }
        }
        std::cout << "\n";
        return 0;
    }

private:
    int m_column = 0;
};

#define GRAMMAR_HAS_MAIN
