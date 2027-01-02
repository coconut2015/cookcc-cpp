#include "calc.hpp"

int
main ()
{
    std::ios::sync_with_stdio (false);
    Calc calc;
    calc.yySetInput (std::cin);
    return calc.yyParse ();
}
