#include "types_parser.hpp"

class [[cookcc::option (base = BaseParser, output = "types_parser.hpp", start = program)]]
Bad : public BaseParser<Bad>
{
public:
    enum class [[cookcc::tokens]]
    Token { NUMBER, NAME, MIXED };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number ();

    [[cookcc::lex ("[a-z]+", token = NAME)]]
    void name ();

    [[cookcc::lex ("'#'", token = MIXED)]]
    long mixed ();

    [[cookcc::lex ("'##'", token = MIXED)]]
    double mixed2 ();

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof ();

    [[cookcc::rule (program, "a b c d e f g h i k")]]
    int program ();

    // another type
    [[cookcc::rule (a, "NUMBER")]]
    double a (int value);

    // no value
    [[cookcc::rule (b, "NAME")]]
    void b (long value);

    // two types
    [[cookcc::rule (c, "MIXED")]]
    void c (long);

    // no value for an empty part
    [[cookcc::rule (d, "'(' NUMBER? ')'", args = 2)]]
    void d (long value);

    // a nonterminal
    [[cookcc::rule (e, "'e' a", args = 2)]]
    void e (long value);

    // a list
    [[cookcc::rule (f, "'f' NUMBER+", args = 2)]]
    void f (long value);

    // a group with alternatives is not a list
    [[cookcc::rule (h, "'h' ( NUMBER NUMBER | NUMBER NAME )", args = 2)]]
    void h (ASTListNode value);

    // an int is the value of a rule too
    [[cookcc::rule (i, "'i' j", args = 2)]]
    void i (long value);

    [[cookcc::rule (j, "'j'")]]
    int j ();

    // no value from a rule
    [[cookcc::rule (k, "'k' l", args = 2)]]
    void k (long value);

    [[cookcc::rule (l, "'l'")]]
    void l ();

    // an action cannot return any value
    [[cookcc::rule (g, "'g'")]]
    YYValue g ();
};
