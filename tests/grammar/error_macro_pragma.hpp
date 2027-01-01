// A tag that cannot be read is still reported when the file turns the compiler's warning off.

#pragma GCC diagnostic ignored "-Wattributes"
#pragma clang diagnostic ignored "-Wunknown-attributes"

#define LEX(p) [[cookcc::lex (p)]]
#define TAGS LEX ("a") LEX ("b")
#define TAG cookcc::lex
#define USING [[using cookcc: lex ("c")]]

// these write no cookcc tag
#define NODISCARD [[nodiscard]]
#define MAYBE(x) [[maybe_unused]] x
#define COOKCC_LEX cookcc_lex
#define UNUSED /* a comment that goes on
  */ [[cookcc::lex ("u")]]
namespace cookcc { using Int = int; }
#define INT cookcc::Int

#ifdef LEX
#if defined (TAGS) && \
    defined (USING)
#endif
#endif

class MacroPragma
{
public:
    LEX ("x")
    void viaMacro ();

    TAGS
    void nested ();

    [[TAG ("t")]]
    void name ();

    USING
    void usingCookcc ();

    // what OUTER writes depends on where it is used
#define INNER [[cookcc::lex ("e")]]
#define OUTER INNER
    OUTER
    void before ();
#undef INNER
#define INNER
    OUTER
    void after ();

    void parameter ([[cookcc::lex ("z")]] int x);

    [[cookcc::lex ("y")]]
    INT direct ();

    NODISCARD MAYBE ([[cookcc::lex ("w")]]) INT COOKCC_LEX ();

#if 0
    LEX ("off")
    [[cookcc::lex ("off")]] void off (), [[cookcc::lex ("off")]];
#endif
};
