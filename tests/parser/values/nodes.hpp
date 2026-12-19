// Parameters of the types ASTNode and ASTListNode: a list is also an ASTNode, and a symbol can be
// either. Actions can also make a value of a node.
#include "nodes_parser.hpp"

#include <iostream>
#include <string>

class [[cookcc::option (base = NodesParser, output = "nodes_parser.hpp",
                        start = program)]] Nodes : public NodesParser<Nodes>
{
public:
    enum class [[cookcc::tokens]] Token { A, B, C };

    [[cookcc::lex ("a", token = A)]]
    [[cookcc::lex ("b", token = B)]]
    [[cookcc::lex ("c", token = C)]]
    std::string letter () { return std::string (yyText ()); }

    [[cookcc::lex (R"([:;()<>])")]]
    int punctuation () { return yyText ()[0]; }

    [[cookcc::lex (R"([ \t\r\n]+)")]]
    void space () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void end () {}

    [[cookcc::rule (program, "line+")]]
    void program () {}

    // a node or a list
    [[cookcc::rule (line, "A ':' (A B | C+) ';'", args = 3)]]
    void either (const ASTNode& node) { print ("either", node); }

    // only a list
    [[cookcc::rule (line, "B ':' C* ';'", args = 3)]]
    void list (ASTListNode node) { print ("list", node); }

    // only a list, as a node
    [[cookcc::rule (line, "C ':' B+ ';'", args = 3)]]
    void listAsNode (ASTNode node) { print ("list as node", node); }

    // values made from a list, a node and any value
    [[cookcc::rule (line, "A joined ';'", args = 2)]]
    void joined (const std::string& text) { std::cout << "joined: " << text << "\n"; }

    [[cookcc::rule (joined, "'(' B+ ')'", args = 2)]]
    std::string joinList (const ASTListNode& node) { return "list " + join (node); }

    [[cookcc::rule (joined, "'<' (B C) '>'", args = 2)]]
    std::string joinNode (ASTNode&& node) { return "node " + join (node); }

    [[cookcc::rule (joined, "C?", args = 1)]]
    std::string joinAny (const YYValue& value)
    {
        return value.empty () ? "nothing" : "any " + std::get<std::string> (value);
    }

private:
    static std::string join (const ASTNode& node)
    {
        std::string r;
        for (const YYValue& value : node)
        {
            r += std::get<std::string> (value);
        }
        return r;
    }

    static void print (const char* what, const ASTNode& node)
    {
        std::cout << what << ":";
        for (const YYValue& value : node)
        {
            std::cout << " " << std::get<std::string> (value);
        }
        std::cout << ", " << (node.empty () ? "empty" : std::to_string (node.size ())) << "\n";
    }
};
