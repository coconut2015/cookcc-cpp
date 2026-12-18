// args: -- -Wno-unknown-attributes -Werror
// A tag written by a macro is still reported when the user's flags turn the warning off or make
// warnings errors: the tool adds its own flags after them.

#define LEX(p) [[cookcc::lex (p)]]

class MacroFlags
{
public:
    LEX ("x")
    void viaMacro ();

    [[cookcc::lex ("y")]]
    void direct ();
};
