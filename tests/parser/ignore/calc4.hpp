// CookCC's tests/java/parser/ignore/calc4: the calculator of ../calc, which ignores
// spaces and comments, and prints the comments before a print statement.

#include "calc4_parser.hpp"

#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

namespace calc4
{
    struct Node;
    using NodePtr = std::unique_ptr<Node>;

    struct Node
    {
        std::string op;
        NodePtr a;
        NodePtr b;
        NodePtr c;
        std::string name;
        long value = 0;

        explicit Node (std::string o, NodePtr x = nullptr, NodePtr y = nullptr, NodePtr z = nullptr)
            : op (std::move (o))
            , a (std::move (x))
            , b (std::move (y))
            , c (std::move (z))
        {
        }
    };

    class [[cookcc::option (base = Calc4Parser, output = "calc4_parser.hpp",
                            start = program)]] Calc : public Calc4Parser<Calc>
    {
    public:
        enum class [[cookcc::tokens]] Token
        {
            SPACE, COMMENT, VARIABLE, INTEGER, WHILE, IF, PRINT,
            IFX [[cookcc::nonassoc]],
            ELSE [[cookcc::nonassoc]],
            GE [[cookcc::left]], LE, EQ, NE, GT, LT,
            ADD [[cookcc::left]], SUB,
            MUL [[cookcc::left]], DIV,
            UMINUS [[cookcc::nonassoc]]
        };

        [[cookcc::lex ("[0-9]+", token = INTEGER)]]
        long integer () { return std::stol (std::string (yyText ())); }

        [[cookcc::lex ("[(){}.;=]")]]
        int punctuation () { return yyText ()[0]; }

        [[cookcc::lex ("'+'", token = ADD)]]
        [[cookcc::lex ("'-'", token = SUB)]]
        [[cookcc::lex ("'*'", token = MUL)]]
        [[cookcc::lex ("'/'", token = DIV)]]
        [[cookcc::lex ("'>'", token = GT)]]
        [[cookcc::lex ("'<'", token = LT)]]
        [[cookcc::lex ("'>='", token = GE)]]
        [[cookcc::lex ("'<='", token = LE)]]
        [[cookcc::lex ("'=='", token = EQ)]]
        [[cookcc::lex ("'!='", token = NE)]]
        std::string op () { return std::string (yyText ()); }

        [[cookcc::lex ("while", token = WHILE)]]
        [[cookcc::lex ("else", token = ELSE)]]
        [[cookcc::lex ("print", token = PRINT)]]
        void keyword () {}

        // an action that returns the token itself
        [[cookcc::lex ("if")]]
        Token ifKeyword () { return Token::IF; }

        [[cookcc::lex ("[a-z]+", token = VARIABLE)]]
        std::string variable () { return std::string (yyText ()); }

        [[cookcc::lex (R"p("//"[^\n]*)p", token = COMMENT)]]
        std::string comment () { return std::string (yyText ()); }

        [[cookcc::lex (R"([ \t\r\n]+)", token = SPACE)]]
        void space () {}

        [[cookcc::lex (".")]]
        void illegal ()
        {
            throw std::runtime_error ("Illegal character: " + std::string (yyText ()));
        }

        [[cookcc::lex ("<<EOF>>", token = $)]]
        void eof () {}

        [[cookcc::rule (program, "function")]]
        [[cookcc::ignore (list = "SPACE COMMENT", capture = "COMMENT")]]
        int program () { return 0; }

        [[cookcc::rule (function, "function stmt", args = 2)]]
        void function (NodePtr stmt) { interpret (stmt.get ()); }

        [[cookcc::rule (function, "")]]
        void function () {}

        [[cookcc::rule (stmt, "';'")]]
        NodePtr empty () { return std::make_unique<Node> (";"); }

        [[cookcc::rule (stmt, "expr ';'")]]
        [[cookcc::rule (stmt, "'{' stmt_list '}'", args = 2)]]
        [[cookcc::rule (stmt_list, "stmt")]]
        [[cookcc::rule (expr, "'(' expr ')'", args = 2)]]
        NodePtr same (NodePtr a) { return a; }

        [[cookcc::rule (stmt, "PRINT expr ';'", args = 2)]]
        NodePtr print (NodePtr&& a)
        {
            NodePtr node = std::make_unique<Node> ("print", std::move (a));
            for (const YYCaptured& c : getCapturedTerminals (1))
            {
                node->name += (node->name.empty () ? "" : "\n") + std::get<std::string> (c.value);
            }
            return node;
        }

        [[cookcc::rule (stmt, "VARIABLE '=' expr ';'", args = (1, 3))]]
        NodePtr assign (const std::string& name, NodePtr a)
        {
            NodePtr node = std::make_unique<Node> ("=", std::move (a));
            node->name = name;
            return node;
        }

        [[cookcc::rule (stmt, "WHILE '(' expr ')' stmt", args = (3, 5))]]
        NodePtr whileLoop (NodePtr a, NodePtr b)
        {
            return std::make_unique<Node> ("while", std::move (a), std::move (b));
        }

        [[cookcc::rule (stmt, "IF '(' expr ')' stmt", precedence = IFX, args = (3, 5))]]
        NodePtr ifThen (NodePtr a, NodePtr b)
        {
            return std::make_unique<Node> ("if", std::move (a), std::move (b));
        }

        [[cookcc::rule (stmt, "IF '(' expr ')' stmt ELSE stmt", args = (3, 5, 7))]]
        NodePtr ifThen (NodePtr a, NodePtr b, NodePtr c)
        {
            return std::make_unique<Node> ("if", std::move (a), std::move (b), std::move (c));
        }

        [[cookcc::rule (stmt_list, "stmt_list stmt")]]
        NodePtr list (NodePtr a, NodePtr b)
        {
            return std::make_unique<Node> (";", std::move (a), std::move (b));
        }

        [[cookcc::rule (expr, "INTEGER")]]
        NodePtr leaf (long value)
        {
            NodePtr node = std::make_unique<Node> ("integer");
            node->value = value;
            return node;
        }

        [[cookcc::rule (expr, "VARIABLE")]]
        NodePtr leaf (std::string& name)
        {
            NodePtr node = std::make_unique<Node> ("variable");
            node->name = std::move (name);
            return node;
        }

        [[cookcc::rule (expr, "SUB expr", precedence = UMINUS, args = 2)]]
        NodePtr negate (NodePtr a) { return std::make_unique<Node> ("negate", std::move (a)); }

        [[cookcc::rule (expr, "expr ADD expr")]]
        [[cookcc::rule (expr, "expr SUB expr")]]
        [[cookcc::rule (expr, "expr MUL expr")]]
        [[cookcc::rule (expr, "expr DIV expr")]]
        [[cookcc::rule (expr, "expr LT expr")]]
        [[cookcc::rule (expr, "expr GT expr")]]
        [[cookcc::rule (expr, "expr GE expr")]]
        [[cookcc::rule (expr, "expr LE expr")]]
        [[cookcc::rule (expr, "expr NE expr")]]
        [[cookcc::rule (expr, "expr EQ expr")]]
        static NodePtr binary (NodePtr a, const std::string& op, NodePtr b)
        {
            return std::make_unique<Node> (op, std::move (a), std::move (b));
        }

    private:
        long interpret (const Node* p)
        {
            if (!p)
            {
                return 0;
            }
            const std::string& op = p->op;
            if (op == "integer")
            {
                return p->value;
            }
            if (op == "variable")
            {
                return m_variables[p->name];
            }
            if (op == "=")
            {
                return m_variables[p->name] = interpret (p->a.get ());
            }
            if (op == "while")
            {
                while (interpret (p->a.get ()) > 0)
                {
                    interpret (p->b.get ());
                }
                return 0;
            }
            if (op == "if")
            {
                interpret (interpret (p->a.get ()) > 0 ? p->b.get () : p->c.get ());
                return 0;
            }
            long a = interpret (p->a.get ());
            if (op == "print")
            {
                if (!p->name.empty ())
                {
                    std::cout << "Comment...\n" << p->name << "\n";
                }
                std::cout << a << "\n";
                return 0;
            }
            if (op == "negate")
            {
                return -a;
            }
            long b = interpret (p->b.get ());
            return op == "+"    ? a + b
                   : op == "-"  ? a - b
                   : op == "*"  ? a * b
                   : op == "/"  ? a / b
                   : op == "<"  ? a < b
                   : op == ">"  ? a > b
                   : op == ">=" ? a >= b
                   : op == "<=" ? a <= b
                   : op == "!=" ? a != b
                   : op == "==" ? a == b
                                : b;
        }

        std::map<std::string, long> m_variables;
    };
}
