// Test: namespaces.
#pragma once

#if 0
#include <string>
#endif

namespace outer
{
    namespace inner
    {
        class [[cookcc::option (base = CalcLexer, output = "calc_lexer.h")]]
        Calc : public CalcLexer<Calc>
        {
        public:
            [[cookcc::lex ("[0-9]+")]]
            void number () {}

            [[cookcc::lex ("[^0-9]")]]
            void other () {}
        };
    }
}
