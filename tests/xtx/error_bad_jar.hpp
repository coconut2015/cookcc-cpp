// args: --cookcc-jar error_bad_jar.hpp
// The CookCC jar given is not a jar.

class BadJar
{
public:
    [[cookcc::lex ("a")]]
    void a ();
};
