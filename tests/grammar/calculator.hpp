// The calculator of DESIGN.md section 3: a grammar that reads without errors.

#include <memory>
#include <string>

namespace calc
{
    struct Node
    {
        virtual ~Node () = default;
    };
    using NodePtr = std::unique_ptr<Node>;

    class [[cookcc::option (lexer_table = "ecs", parser_table = "compressed")]]
    Calculator
    {
    public:
        enum class [[cookcc::tokens]]
        Token
        {
            VARIABLE [[cookcc::group]], INTEGER, WHILE, IF, PRINT, ASSIGN, SEMICOLON,
            IFX      [[cookcc::group]],
            ELSE     [[cookcc::group]],
            GE       [[cookcc::left]], LE, EQ, NE, LT, GT,
            ADD      [[cookcc::left]], SUB,
            MUL      [[cookcc::left]], DIV,
            UMINUS   [[cookcc::left]]
        };

        [[cookcc::shortcut (ws, R"([ \t\r\n])")]]
        [[cookcc::lex (R"({ws}+)")]]
        void ignoreWhiteSpace () {}

        [[cookcc::lex (R"([0-9]+)", token = INTEGER)]]
        int parseInt ();

        [[cookcc::lex ("while", token = WHILE)]]
        [[cookcc::lex ("if",    token = IF)]]
        [[cookcc::lex ("else",  token = Token::ELSE)]]
        [[cookcc::lex ("print", token = PRINT)]]
        void parseKeyword () {}

        [[cookcc::lex ("[a-z]+", token = VARIABLE, state = "INITIAL", nocase = true)]]
        std::string parseVariable ();

        [[cookcc::lex ("<<EOF>>", token = $)]]
        void parseEOF () {}

        [[cookcc::rule (program, "stmt_list")]]
        [[cookcc::ignore (list = "SPACE COMMENT", capture = "COMMENT")]]
        int parseProgram () { return 0; }

        [[cookcc::rule (stmt, "'.'", value = false)]]
        int parseStop () { return 2; }

        [[cookcc::rule (stmt, "VARIABLE ASSIGN expr SEMICOLON", args = (1, 3))]]
        NodePtr parseAssign (const std::string& var, NodePtr&& expr);

        [[cookcc::rule (expr, "'-' expr", precedence = UMINUS, args = 2)]]
        NodePtr parseNegate (NodePtr e);

        [[cookcc::rule (expr, "expr '+' expr", args = (1, 3))]]
        [[cookcc::rule (expr, "expr '-' expr", args = (1, 3))]]
        NodePtr parseBinary (NodePtr a, NodePtr b);

        [[cookcc::rule (stmt_list, "stmt*")]]
        void parseStatements ();
    };
}
