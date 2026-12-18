// A C++ error stops the tool: types cannot be trusted after one (an unknown type becomes int).

class Parse
{
public:
    [[cookcc::lex ("a")]]
    Missing unknownType ();
};
