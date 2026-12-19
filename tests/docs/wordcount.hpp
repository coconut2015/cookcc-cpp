// The first lexer of the user guide (docs_src/guide/lexer.rst).
#include "wordcount_lexer.hpp"

#include <iostream>

class [[cookcc::option (base = WordCountLexer, output = "wordcount_lexer.hpp")]]
    WordCount : public WordCountLexer<WordCount>
{
public:
    [[cookcc::lex ("[a-zA-Z]+")]]
    void word () { ++m_words; }

    [[cookcc::lex (R"(\n)")]]
    void newLine () { ++m_lines; }

    [[cookcc::lex (".")]]
    void other () {}

    [[cookcc::lex ("<<EOF>>")]]
    int end ()
    {
        std::cout << m_lines << " lines, " << m_words << " words\n";
        return 0;
    }

private:
    int m_lines = 0;
    int m_words = 0;
};
