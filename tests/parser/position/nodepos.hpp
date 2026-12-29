// CookCC tests/java/parser/position: yyGetLine () and the other functions for the symbols of a
// rule, the position in the default message of a syntax error, and the positions of nodes.
#include "nodepos_parser.hpp"

#include "../ext/show.hpp"

#include <iostream>
#include <string>
#include <variant>

class [[cookcc::option (base = NodePosParser, output = "nodepos_parser.hpp", start = program,
                        position = true)]]
NodePos : public NodePosParser<NodePos>
{
public:
    enum class [[cookcc::tokens]]
    Token { NAME, NUMBER };

    [[cookcc::lex ("[a-z]+", token = NAME)]]
    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    [[cookcc::lex ("[,]", token = ',')]]
    [[cookcc::lex ("[!]", token = '!')]]
    [[cookcc::lex ("[(]", token = '(')]]
    [[cookcc::lex ("[)]", token = ')')]]
    std::string text () { return std::string (yyText ()); }

    [[cookcc::lex (R"([ \t\n]+)")]]
    void ignore () {}

    [[cookcc::lex (".")]]
    int other () { return yyText ()[0]; }

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "")]]
    [[cookcc::rule (program, "program stmt")]]
    void program () {}

    [[cookcc::rule (stmt, "assign ';'")]]
    void stmt () { print ("stmt", 0); }

    [[cookcc::rule (stmt, "error ';'")]]
    void error () { print ("error", 1); }

    [[cookcc::rule (assign,
                    "NAME (',' NAME)* '=' NUMBER+ ('!' '!')? '[' (NAME ':' NUMBER) ']' "
                    "(NAME | '(' NAME ')')",
                    args = (2, 4, 5, 9, 11))]]
    void assign (const ASTListNode& names, const ASTListNode& numbers, const YYValue& marks,
                 const std::string& number, const YYValue& choice)
    {
        print ("assign", 0);
        print ("name", 1);
        print ("more names", names);
        print ("=", 3);
        print ("numbers", numbers);
        print ("marks", marks);
        print ("marks", 5);
        print ("pair", 7);
        std::cerr << "number " << number << "\n";
        print ("choice", choice);
    }

private:
    // to stderr, as the syntax errors
    void print (const char* text, int symbol)
    {
        std::cerr << text << " " << yyGetLine (symbol) << ":" << yyGetColumn (symbol) << "@"
                  << yyGetOffset (symbol) << " to " << yyGetEndLine (symbol) << ":"
                  << yyGetEndColumn (symbol) << "@" << yyGetEndOffset (symbol) << "\n";
    }

    static void print (const char* text, const ASTNode& node)
    {
        std::cerr << text << " " << node.getLine () << ":" << node.getColumn () << "@"
                  << node.getOffset () << " to " << node.getEndLine () << ":"
                  << node.getEndColumn () << "@" << node.getEndOffset () << " " << show (node)
                  << "\n";
    }

    static void print (const char* text, const YYValue& value)
    {
        if (const ASTNode* node = std::get_if<ASTNode> (&value))
        {
            print (text, *node);
        }
        else
        {
            const std::string* string = std::get_if<std::string> (&value);
            std::cerr << text << " " << (string ? *string : "null") << "\n";
        }
    }
};
