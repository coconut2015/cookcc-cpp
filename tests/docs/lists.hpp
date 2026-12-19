// The operators of the extended grammar and their values (docs_src/guide/values.rst).
#include "lists_parser.hpp"

#include <iostream>
#include <string>
#include <utility>

class [[cookcc::option (base = ListsParser, output = "lists_parser.hpp",
                        start = program)]] Lists : public ListsParser<Lists>
{
public:
    enum class [[cookcc::tokens]] Token { NUMBER, NAME };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number () { return std::stol (std::string (yyText ())); }

    [[cookcc::lex ("[a-z]+", token = NAME)]]
    std::string name () { return std::string (yyText ()); }

    [[cookcc::lex ("[:,;]")]]
    int punctuation () { return yyText ()[0]; }

    [[cookcc::lex (R"([ \t\r\n]+)")]]
    void space () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void end () {}

    [[cookcc::rule (program, "sum*")]]
    void program () {}

    // [rules]
    // one or more numbers, after an optional name
    [[cookcc::rule (sum, "NAME? ':' NUMBER+ ';'", args = (1, 3))]]
    void sum (YYValue name, ASTListNode numbers)
    {
        long total = 0;
        for (const YYValue& number : numbers)
        {
            total += std::get<long> (number);
        }
        std::cout << (name.empty () ? "unnamed" : std::get<std::string> (name)) << ": " << total
                  << "\n";
    }
    // [rules end]
};
