#include "calc.hpp"

int
main ()
{
    std::ios::sync_with_stdio (false);
    Calc calc;
    calc.setInput (std::cin);
    return calc.yyParse ();
}
