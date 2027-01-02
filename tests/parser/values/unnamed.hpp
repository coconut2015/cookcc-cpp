// A grammar class in an unnamed namespace, with parameters of the types of its base class and a value
// type of its own. Not from CookCC: unnamed.output was checked by hand.

#include "unnamed_parser.hpp"

#include <iostream>
#include <string>

#define GRAMMAR_HAS_MAIN

namespace outer
{
    namespace
    {
        class [[cookcc::option (base = UnnamedParser, output = "unnamed_parser.hpp", start = all)]]
        Unnamed : public UnnamedParser<Unnamed>
        {
        public:
            struct Item
            {
                std::string text;
            };

            enum class [[cookcc::tokens]]
            Token { WORD, NUMBER };

            [[cookcc::lex ("[a-z]", token = WORD)]]
            std::string word () { return std::string (yyText ()); }

            [[cookcc::lex ("[0-9]", token = NUMBER)]]
            int number () { return yyText ()[0] - '0'; }

            [[cookcc::lex ("[()]")]]
            int paren () { return yyText ()[0]; }

            [[cookcc::lex (R"(.|\n)")]]
            void skip () {}

            [[cookcc::lex ("<<EOF>>", token = $)]]
            void eof () {}

            [[cookcc::rule (item, "WORD")]]
            Item item (std::string text) { return Item{text + "!"}; }

            [[cookcc::rule (group, "WORD NUMBER")]]
            std::string group (std::string word, int number)
            {
                return word + std::to_string (number);
            }

            [[cookcc::rule (all, "'(' item+ ')' group ( NUMBER NUMBER | NUMBER WORD )", args = (2, 4, 5))]]
            void all (ASTListNode& items, const YYValue& last, ASTNode pair)
            {
                for (YYValue& value : items)
                {
                    std::cout << std::get<Item> (value).text << "\n";
                }
                std::cout << std::get<std::string> (last) << "\n" << pair.size () << "\n";
            }

            static int testMain (int, char**)
            {
                Unnamed parser;
                parser.yySetInput (std::string_view ("(a b) c7 8 9"));
                return parser.yyParse ();
            }
        };
    }
}
