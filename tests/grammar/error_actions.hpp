// Tags on things that are not actions, and actions with the wrong shape.

#include <string>

class Actions
{
public:
    [[cookcc::lex ("a")]]
    Actions ();

    [[cookcc::lex ("b")]]
    ~Actions ();

    [[cookcc::lex ("c")]]
    int field;

    [[cookcc::rule (s, "A")]]
    static int staticField;

    using Alias [[cookcc::lex ("d")]] = int;

    [[cookcc::rule (s, "A")]]
    operator bool () const;

    [[cookcc::lex ("e")]]
    void lexWithParameter (int x);

    [[cookcc::lex ("f")]]
    std::string lexWithoutToken ();

    template <class T>
    [[cookcc::rule (s, "A")]]
    T templated (T t);
};
