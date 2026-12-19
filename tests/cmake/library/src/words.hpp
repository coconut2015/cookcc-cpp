#pragma once

#include <words/words_lexer.hpp>

#include "count.hpp"

#ifndef WORDS_INTERNAL
#error "no macro from the target"
#endif
#if WORDS_CXX != 1
#error "no macro that is only for C++"
#endif
#ifndef WORDS_LATE
#error "no macro that was set after the call"
#endif
#if !(defined(_MSVC_LANG) && _MSVC_LANG >= 202002L) && __cplusplus < 202002L
#error "not the C++ standard of the target"
#endif

class [[cookcc::option (base = WordsLexer, output = "../gen/words/words_lexer.hpp")]]
    Words : public WordsLexer<Words>
{
public:
    [[cookcc::lex ("[a-z]+")]]
    void word () { ++m_count.value; }

    [[cookcc::lex (R"(.|\n)")]]
    void other () {}

    [[cookcc::lex ("<<EOF>>")]]
    int eof () { return 0; }

    Count
    count () const
    {
        return m_count;
    }

private:
    Count m_count{};
};
