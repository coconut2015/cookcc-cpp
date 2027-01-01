// A tag that cannot be read is still reported when the file turns the compiler's warning off.

#include "warnings_off.h"

#pragma GCC diagnostic ignored "-Wattributes"
_Pragma ("clang diagnostic ignored \"-Wunknown-attributes\"")

#define LEX(p) [[cookcc::lex (p)]]
#define TAGS LEX ("a") LEX ("b")
#define TAG cookcc::lex
#define PASS(ns) [[ns::lex ("d")]]
#define USING [[using cookcc: lex ("c")]]

// these write no cookcc tag
#define NODISCARD [[nodiscard]]
#define MAYBE(x) [[maybe_unused]] x
#define COOKCC_LEX cookcc_lex
#define UNUSED /* a comment that goes on
  */ [[cookcc::lex ("u")]]
namespace cookcc { using Int = int; }
#define INT cookcc::Int

%:define DIGRAPH [[cookcc::lex ("v")]]

#ifdef LEX
#if defined (TAGS) && \
    defined (USING)
#endif
#endif

// a question about the flag has the same answer as before
#if __has_warning("-Wunknown-attributes") && __has_warning( \
    "-Wattributes")
#define ASKED [[maybe_unused]]
#else
#define ASKED [[cookcc::lex ("w")]]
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

    ASKED void asked ();

    void parameter ([[cookcc::lex ("z")]] int x);

    [[cookcc::lex ("y")]]
    INT direct ();

    NODISCARD MAYBE ([[cookcc::lex ("w")]]) INT COOKCC_LEX ();

    PASS (cookcc)
    void passed ();

    // these become text, or nothing
#define STRINGIFY(...) #__VA_ARGS__
#define DROP(...)
#define TEXT STRINGIFY (LEX)
    const char* text = STRINGIFY ([[cookcc::lex ("s")]]);
    const char* nested2 = TEXT;
    DROP ([[cookcc::lex ("s")]])

    // INNER is a type here
#undef INNER
    using INNER = int;
    OUTER value;

#if 0
    LEX ("off")
    [[cookcc::lex ("off")]] void off (), [[cookcc::lex ("off")]];
#endif
};
