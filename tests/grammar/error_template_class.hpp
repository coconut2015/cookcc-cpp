// A grammar class cannot be a template: its types would be dependent.

template <class V>
class Templated
{
public:
    [[cookcc::rule (s, "A")]]
    V value ();
};
