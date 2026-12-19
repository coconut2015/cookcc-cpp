#include "token_name_parser.hpp"

class [[cookcc::option (base = BaseParser, output = "token_name_parser.hpp",
                        recovery = maybe)]] Bad : public BaseParser<Bad>
{
public:
    enum class [[cookcc::tokens]] Token
    {
        A [[cookcc::token_name ("")]],
        B [[cookcc::token_name ("a\tb")]],
        C [[cookcc::token_name]],
        D [[cookcc::token_name (name)]]
    };
    enum class Other { X [[cookcc::token_name ("x")]] };

    [[cookcc::token_name ("f")]]
    void f ();

    [[cookcc::rule (program, "A")]]
    void program ();
};
