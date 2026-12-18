/*
 * Copyright (c) 2026, Heng Yuan
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// M0 spike: what libclang 22 shows of [[cookcc::...]] tags, method types and macros.
// Not part of the tool. Usage: scan <header> [clang args...]

#include <clang-c/Index.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{

std::string
str (CXString s)
{
    const char* c = clang_getCString (s);
    std::string r = c ? c : "";
    clang_disposeString (s);
    return r;
}

struct Tok
{
    CXTokenKind kind;
    std::string text;
    unsigned offset;    // start offset in the main file
    unsigned line;
    unsigned column;
};

CXTranslationUnit g_tu;
CXFile g_file;
std::vector<Tok> g_toks;

struct Expansion
{
    unsigned begin;
    unsigned end;       // offsets in the main file
    std::string name;
    bool hasCookcc;     // the macro's definition mentions cookcc
};
std::vector<Expansion> g_expansions;

unsigned
offsetOf (CXSourceLocation loc)
{
    CXFile f;
    unsigned line, col, off;
    clang_getExpansionLocation (loc, &f, &line, &col, &off);
    return off;
}

std::string
pos (CXSourceLocation loc)
{
    CXFile f;
    unsigned line, col, off;
    clang_getExpansionLocation (loc, &f, &line, &col, &off);
    return std::to_string (line) + ":" + std::to_string (col);
}

bool
inMainFile (CXCursor c)
{
    CXFile f;
    clang_getExpansionLocation (clang_getCursorLocation (c), &f, nullptr, nullptr, nullptr);
    return f && clang_File_isEqual (f, g_file);
}

// Index of the first token whose offset is >= off.
size_t
tokenAt (unsigned off)
{
    size_t lo = 0, hi = g_toks.size ();
    while (lo < hi)
    {
        size_t mid = (lo + hi) / 2;
        if (g_toks[mid].offset < off)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}

void
tokenizeMainFile ()
{
    size_t size = 0;
    clang_getFileContents (g_tu, g_file, &size);
    CXSourceRange range = clang_getRange (clang_getLocationForOffset (g_tu, g_file, 0),
                                          clang_getLocationForOffset (g_tu, g_file, (unsigned)size));
    CXToken* toks = nullptr;
    unsigned n = 0;
    clang_tokenize (g_tu, range, &toks, &n);
    for (unsigned i = 0; i < n; ++i)
    {
        CXSourceLocation loc = clang_getTokenLocation (g_tu, toks[i]);
        CXFile f;
        unsigned line, col, off;
        clang_getSpellingLocation (loc, &f, &line, &col, &off);
        g_toks.push_back ({ clang_getTokenKind (toks[i]), str (clang_getTokenSpelling (g_tu, toks[i])),
                            off, line, col });
    }
    clang_disposeTokens (g_tu, toks, n);
}

bool
isPunct (size_t i, const char* s)
{
    return i < g_toks.size () && g_toks[i].kind == CXToken_Punctuation && g_toks[i].text == s;
}

// Text of tokens [b, e), comments left out.
std::string
join (size_t b, size_t e)
{
    std::string r;
    for (size_t i = b; i < e; ++i)
    {
        if (g_toks[i].kind == CXToken_Comment)
            continue;
        if (!r.empty ())
            r += ' ';
        r += g_toks[i].text;
    }
    return r;
}

// If tokens at i start "[[", returns the index just past the matching "]]", else 0.
size_t
attrGroupEnd (size_t i)
{
    if (!isPunct (i, "[") || !isPunct (i + 1, "["))
        return 0;
    int depth = 0;
    for (size_t j = i; j < g_toks.size (); ++j)
    {
        if (g_toks[j].kind != CXToken_Punctuation)
            continue;
        const std::string& t = g_toks[j].text;
        if (t == "[" || t == "(" || t == "{")
            ++depth;
        else if (t == "]" || t == ")" || t == "}")
        {
            if (--depth == 0)
                return j + 1;
        }
    }
    return 0;
}

// For a "]]" ending just before index e, returns the index of its "[[", else (size_t)-1.
size_t
attrGroupStart (size_t e)
{
    if (e < 2 || !isPunct (e - 1, "]") || !isPunct (e - 2, "]"))
        return (size_t)-1;
    int depth = 0;
    for (size_t j = e; j-- > 0;)
    {
        if (g_toks[j].kind != CXToken_Punctuation)
            continue;
        const std::string& t = g_toks[j].text;
        if (t == "]" || t == ")" || t == "}")
            ++depth;
        else if (t == "[" || t == "(" || t == "{")
        {
            if (--depth == 0)
                return j;
        }
    }
    return (size_t)-1;
}

const Expansion*
expansionEndingAt (unsigned off)
{
    for (const Expansion& x : g_expansions)
        if (x.end == off)
            return &x;
    return nullptr;
}

// Scan backward from token index e over [[...]] groups, comments and macro expansions.
void
scanBefore (size_t e, const char* indent)
{
    std::vector<std::string> found;
    size_t i = e;
    while (i > 0)
    {
        if (g_toks[i - 1].kind == CXToken_Comment)
        {
            found.push_back ("comment " + std::to_string (g_toks[i - 1].line) + ":" +
                             std::to_string (g_toks[i - 1].column));
            --i;
            continue;
        }
        size_t s = attrGroupStart (i);
        if (s != (size_t)-1)
        {
            found.push_back ("attr  " + std::to_string (g_toks[s].line) + ":" +
                             std::to_string (g_toks[s].column) + "  " + join (s, i));
            i = s;
            continue;
        }
        // a macro expansion whose last token ends right before i
        const Tok& last = g_toks[i - 1];
        const Expansion* x = expansionEndingAt (last.offset + (unsigned)last.text.size ());
        if (x)
        {
            found.push_back ("MACRO " + x->name + (x->hasCookcc ? "  (definition has cookcc)" : ""));
            i = tokenAt (x->begin);
            continue;
        }
        break;
    }
    if (i > 0)
        std::printf ("%sbefore: stopped at '%s' %u:%u\n", indent, g_toks[i - 1].text.c_str (),
                     g_toks[i - 1].line, g_toks[i - 1].column);
    for (auto it = found.rbegin (); it != found.rend (); ++it)
        std::printf ("%sbefore: %s\n", indent, it->c_str ());
}

// [[...]] groups in tokens [b, e).
void
scanInside (size_t b, size_t e, const char* label, const char* indent)
{
    for (size_t i = b; i < e; ++i)
    {
        size_t end = attrGroupEnd (i);
        if (end)
        {
            std::printf ("%s%s: attr %u:%u  %s\n", indent, label, g_toks[i].line, g_toks[i].column,
                         join (i, end).c_str ());
            i = end - 1;
        }
    }
}

std::string
typeInfo (CXType t, CXPrintingPolicy policy)
{
    std::string r = "'" + str (clang_getTypeSpelling (t)) + "'";
    r += " kind=" + str (clang_getTypeKindSpelling (t.kind));
    r += " canonical='" + str (clang_getTypeSpelling (clang_getCanonicalType (t))) + "'";
    r += " qualified='" + str (clang_getFullyQualifiedName (t, policy, 0)) + "'";
    CXType bare = clang_getUnqualifiedType (clang_getNonReferenceType (t));
    r += " bare='" + str (clang_getFullyQualifiedName (bare, policy, 0)) + "'";
    if (t.kind == CXType_Elaborated)
        r += " named='" + str (clang_getTypeSpelling (clang_Type_getNamedType (t))) + "'";
    return r;
}

void
printTypes (CXCursor c)
{
    CXPrintingPolicy policy = clang_getCursorPrintingPolicy (c);
    std::printf ("    returns %s\n", typeInfo (clang_getCursorResultType (c), policy).c_str ());
    int n = clang_Cursor_getNumArguments (c);
    for (int i = 0; i < n; ++i)
    {
        CXCursor a = clang_Cursor_getArgument (c, (unsigned)i);
        std::printf ("    param %s: %s\n", str (clang_getCursorSpelling (a)).c_str (),
                     typeInfo (clang_getCursorType (a), policy).c_str ());
    }
    if (c.kind == CXCursor_FunctionTemplate)
    {
        // a function template has no arguments through the cursor API; read its parameters
        clang_visitChildren (
            c,
            [] (CXCursor child, CXCursor, CXClientData data) {
                if (child.kind == CXCursor_ParmDecl)
                    std::printf ("    param %s: %s\n", str (clang_getCursorSpelling (child)).c_str (),
                                 typeInfo (clang_getCursorType (child), *(CXPrintingPolicy*)data).c_str ());
                return CXChildVisit_Continue;
            },
            &policy);
    }
    clang_PrintingPolicy_dispose (policy);
}

void
printAnnotations (CXCursor c)
{
    clang_visitChildren (
        c,
        [] (CXCursor child, CXCursor, CXClientData) {
            if (child.kind == CXCursor_AnnotateAttr)
                std::printf ("    annotate: \"%s\"\n", str (clang_getCursorSpelling (child)).c_str ());
            else if (clang_isAttribute (child.kind))
                std::printf ("    attribute in AST: %s\n", str (clang_getCursorKindSpelling (child.kind)).c_str ());
            return CXChildVisit_Continue;
        },
        nullptr);
}

bool g_types = false;

void
report (CXCursor c)
{
    CXSourceRange ext = clang_getCursorExtent (c);
    CXSourceLocation loc = clang_getCursorLocation (c);
    std::printf ("%s %s  extent %s-%s  name at %s  hasAttrs=%u\n",
                 str (clang_getCursorKindSpelling (c.kind)).c_str (), str (clang_getCursorSpelling (c)).c_str (),
                 pos (clang_getRangeStart (ext)).c_str (), pos (clang_getRangeEnd (ext)).c_str (),
                 pos (loc).c_str (), clang_Cursor_hasAttrs (c));

    size_t extBegin = tokenAt (offsetOf (clang_getRangeStart (ext)));
    size_t name = tokenAt (offsetOf (loc));
    size_t extEnd = tokenAt (offsetOf (clang_getRangeEnd (ext)));
    scanBefore (extBegin, "    ");
    scanInside (extBegin, name, "inside, before name", "    ");
    for (const Expansion& x : g_expansions)
        if (x.begin >= offsetOf (clang_getRangeStart (ext)) && x.begin < offsetOf (loc))
            std::printf ("    inside, before name: MACRO %s%s\n", x.name.c_str (),
                         x.hasCookcc ? "  (definition has cookcc)" : "");
    // after the name: up to "(" for functions, to the end of the extent otherwise
    size_t afterEnd = extEnd;
    for (size_t i = name + 1; i < extEnd; ++i)
        if (isPunct (i, "(") || isPunct (i, "{") || isPunct (i, ":") || isPunct (i, "="))
        {
            afterEnd = i;
            break;
        }
    scanInside (name + 1, afterEnd, "after name", "    ");
    // just past the extent
    for (size_t i = extEnd; size_t end = attrGroupEnd (i); i = end)
        std::printf ("    after extent: attr %u:%u  %s\n", g_toks[i].line, g_toks[i].column,
                     join (i, end).c_str ());
    printAnnotations (c);
    if (g_types && (c.kind == CXCursor_CXXMethod || c.kind == CXCursor_FunctionTemplate))
        printTypes (c);
}

CXChildVisitResult
visit (CXCursor c, CXCursor, CXClientData)
{
    if (!inMainFile (c))
        return CXChildVisit_Continue;
    switch (c.kind)
    {
        case CXCursor_Namespace:
            return CXChildVisit_Recurse;
        case CXCursor_ClassDecl:
        case CXCursor_StructDecl:
        case CXCursor_ClassTemplate:
        case CXCursor_EnumDecl:
            report (c);
            return CXChildVisit_Recurse;
        case CXCursor_EnumConstantDecl:
        case CXCursor_CXXMethod:
        case CXCursor_FunctionTemplate:
        case CXCursor_FunctionDecl:
        case CXCursor_FieldDecl:
        case CXCursor_VarDecl:
            report (c);
            return CXChildVisit_Continue;
        default:
            return CXChildVisit_Continue;
    }
}

std::vector<std::pair<std::string, CXCursor>> g_macroDefs;

// Does a macro definition mention cookcc, directly or through the macros it uses?
bool
definitionHasCookcc (CXCursor def, int depth)
{
    if (depth > 8)
        return false;
    bool found = false;
    std::string self = str (clang_getCursorSpelling (def));
    CXToken* toks = nullptr;
    unsigned n = 0;
    clang_tokenize (g_tu, clang_getCursorExtent (def), &toks, &n);
    for (unsigned i = 0; i < n && !found; ++i)
    {
        std::string t = str (clang_getTokenSpelling (g_tu, toks[i]));
        if (t.find ("cookcc") != std::string::npos)
            found = true;
        else if (clang_getTokenKind (toks[i]) == CXToken_Identifier && t != self)
            for (auto& [name, other] : g_macroDefs)
                if (name == t && definitionHasCookcc (other, depth + 1))
                    found = true;
    }
    clang_disposeTokens (g_tu, toks, n);
    return found;
}

CXChildVisitResult
collectMacroDefs (CXCursor c, CXCursor, CXClientData)
{
    if (c.kind == CXCursor_MacroDefinition)
        g_macroDefs.emplace_back (str (clang_getCursorSpelling (c)), c);
    return CXChildVisit_Continue;
}

CXChildVisitResult
collectExpansions (CXCursor c, CXCursor, CXClientData)
{
    if (c.kind != CXCursor_MacroExpansion || !inMainFile (c))
        return CXChildVisit_Continue;
    CXSourceRange ext = clang_getCursorExtent (c);
    Expansion x { offsetOf (clang_getRangeStart (ext)), offsetOf (clang_getRangeEnd (ext)),
                  str (clang_getCursorSpelling (c)), false };
    CXCursor def = clang_getCursorReferenced (c);
    if (!clang_Cursor_isNull (def))
        x.hasCookcc = definitionHasCookcc (def, 0);
    g_expansions.push_back (x);
    return CXChildVisit_Continue;
}

}   // namespace

int
main (int argc, char** argv)
{
    if (argc < 2)
    {
        std::fprintf (stderr, "usage: scan [--types] <header> [clang args...]\n");
        return 2;
    }
    int a = 1;
    if (std::strcmp (argv[a], "--types") == 0)
    {
        g_types = true;
        ++a;
    }
    const char* file = argv[a++];
    std::vector<const char*> args = { "-x", "c++", "-std=c++20", "-D__COOKCC__" };
    for (; a < argc; ++a)
        args.push_back (argv[a]);

    CXIndex index = clang_createIndex (0, 0);
    CXErrorCode err = clang_parseTranslationUnit2 (
        index, file, args.data (), (int)args.size (), nullptr, 0,
        CXTranslationUnit_DetailedPreprocessingRecord | CXTranslationUnit_SkipFunctionBodies, &g_tu);
    if (err != CXError_Success)
    {
        std::fprintf (stderr, "parse failed: %d\n", (int)err);
        return 1;
    }
    std::printf ("libclang: %s\n", str (clang_getClangVersion ()).c_str ());
    for (unsigned i = 0, n = clang_getNumDiagnostics (g_tu); i < n; ++i)
    {
        CXDiagnostic d = clang_getDiagnostic (g_tu, i);
        // the formatted location is the spelling location (inside a macro definition for a tag
        // a macro writes); the expansion location is where the macro is used
        std::printf ("diag: %s  [expansion at %s, option %s]\n",
                     str (clang_formatDiagnostic (d, CXDiagnostic_DisplaySourceLocation |
                                                         CXDiagnostic_DisplayColumn))
                         .c_str (),
                     pos (clang_getDiagnosticLocation (d)).c_str (),
                     str (clang_getDiagnosticOption (d, nullptr)).c_str ());
        clang_disposeDiagnostic (d);
    }
    g_file = clang_getFile (g_tu, file);
    tokenizeMainFile ();
    unsigned comments = 0;
    for (const Tok& t : g_toks)
        comments += t.kind == CXToken_Comment;
    std::printf ("tokens: %zu, of them comments: %u\n", g_toks.size (), comments);

    CXCursor root = clang_getTranslationUnitCursor (g_tu);
    clang_visitChildren (root, collectMacroDefs, nullptr);
    clang_visitChildren (root, collectExpansions, nullptr);
    clang_visitChildren (root, visit, nullptr);

    clang_disposeTranslationUnit (g_tu);
    clang_disposeIndex (index);
    return 0;
}
