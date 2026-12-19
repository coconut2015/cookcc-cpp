#include "count.hpp"

#include <iostream>

int
main ()
{
    std::cout << countWords ("one two  three").value << " words\n";
}
