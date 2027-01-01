/* Test: no #include, and block comments above the class.
   The #include goes above them, and not inside. */

/*
  This class has a comment
  with lines that do not start with a star.
*/
class [[cookcc::option (base = CalcLexer, output = "calc_lexer.h")]]
Calc : public CalcLexer<Calc>
{
public:
    [[cookcc::lex ("[0-9]+")]]
    void number () {}

    [[cookcc::lex ("[^0-9]")]]
    void other () {}
};
