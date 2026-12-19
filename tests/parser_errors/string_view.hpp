#include "string_view_parser.hpp"

#include <string>
#include <string_view>

using Text = std::string_view;

class [[cookcc::option (base = BaseParser, output = "string_view_parser.hpp",
                        start = program)]] Bad : public BaseParser<Bad>
{
public:
    enum class [[cookcc::tokens]] Token { NAME, NUMBER, WORD };

    [[cookcc::lex ("[a-z]+", token = NAME)]]
    std::string_view name ();

    // an alias, and a reference
    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    const Text& number ();

    // not an error
    [[cookcc::lex ("[A-Z]+", token = WORD)]]
    std::string word ();

    [[cookcc::lex (R"(.|\n)")]]
    void skip ();

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof ();

    [[cookcc::rule (program, "NAME NUMBER WORD")]]
    void program (std::string_view name, Text number, std::string word);
};
