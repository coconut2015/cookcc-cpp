// args: -std=c++20
// Method types (SPIKES.md, spike 2): typedefs keep their names, nested classes and namespaces are
// spelled in full, and the token enum as a lex result is the token.

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace calc
{
    struct Node
    {
    };
    typedef std::unique_ptr<Node> NodePtr;
    using Text = std::string;

    namespace inner
    {
        class [[cookcc::option (lexer_table = full, start = list, line_mode = true, position = true,
                                parser_table = ecs, warn_backup = true, long_tokens = false,
                                utf8 = true)]]
        Types
        {
        public:
            struct Item
            {
            };

            enum [[cookcc::tokens]]
            Token
            {
                NUMBER,
                WORD
            };

            [[cookcc::lex ("[0-9]+")]]
            Token number ();

            [[cookcc::lex ("[a-z]+")]]
            int word ();

            [[cookcc::lex ("x", token = WORD)]]
            Text text ();

            [[cookcc::lex ("y", token = calc::inner::Types::WORD)]]
            std::string_view view ();

            [[cookcc::rule (item, "WORD")]]
            Item makeItem (const Text& word);

            [[cookcc::rule (list, "item+")]]
            std::vector<Item> makeList (std::vector<Item>&& items);

            [[cookcc::rule (node, "NUMBER")]]
            auto makeNode (int number) -> NodePtr;

            // deduced from std::vector<Item>::value_type, a name that is not valid here
            [[cookcc::rule (first, "list")]]
            auto first (const std::vector<Item>& list) { return list.front (); }
        };
    }
}
