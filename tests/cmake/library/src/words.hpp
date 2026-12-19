#pragma once

#include <words/words_lexer.hpp>

#include "count.hpp"

#ifndef WORDS_INTERNAL
#error "no macro from the target"
#endif
#if !defined(_MSVC_LANG) && __cplusplus < 202002L
#error "not the C++ standard of the target"
#endif

class [[cookcc::option (base = WordsLexer)]] Words : public WordsLexer<Words>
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
