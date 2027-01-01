// args: -- -Werror -w
// -w must not hide the tag that a macro wrote, and the user's warnings must stay off
#define TAG [[cookcc::lex ("b")]]
#warning "an error if -w only went away"

// -w is stronger than this too
#pragma GCC diagnostic error "-Wdeprecated-declarations"
[[deprecated]] int old ();
using Old = decltype (old ());

class NoWarnings
{
public:
    [[cookcc::lex ("a")]]
    void direct ();

    TAG void macro ();
};
