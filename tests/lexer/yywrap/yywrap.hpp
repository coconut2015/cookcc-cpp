// CookCC tests/java/lexer/yywrap/yywrap.xcc: yyWrap () sets a second input at the end of the
// first.

#include "yywrap_lexer.hpp"

#include <fstream>
#include <iostream>

class [[cookcc::option (base = YyWrapLexer, output = "yywrap_lexer.hpp",
                        yywrap = true)]] YyWrap : public YyWrapLexer<YyWrap>
{
public:
    [[cookcc::lex ("f/<<EOF>>")]]
    void f () { std::cout << "*" << yyText () << "*"; }

    [[cookcc::lex (R"(.|\n)")]]
    void other () { echo (); }

    [[cookcc::lex ("<<EOF>>")]]
    int eof ()
    {
        std::cout << "[[EOF]]\n";
        return 0;
    }

    bool yyWrap ()
    {
        if (m_first)
        {
            m_first = false;
            m_file.open ("test.input", std::ios::binary);
            setInput (m_file);
            return false;
        }
        return true;
    }

private:
    bool m_first = true;
    std::ifstream m_file;
};
