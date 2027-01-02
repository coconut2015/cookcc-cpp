#include "words.hpp"

Count
countWords (std::string_view text)
{
    Words words;
    words.yySetInput (text);
    words.yyLex ();
    return words.count ();
}
