// args: --cookcc-jar no-such-cookcc.jar
// The CookCC jar given does not exist.

class MissingJar
{
public:
    [[cookcc::lex ("a")]]
    void a ();
};
