// With .|\n and <<EOF>>, the state covers everything and CookCC gives no warning.

class Covered
{
public:
    [[cookcc::lex (R"(.|\n)")]]
    void other ();

    [[cookcc::lex ("<<EOF>>")]]
    void eof ();
};
