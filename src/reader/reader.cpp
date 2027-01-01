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
#include "reader/reader.hpp"

#include "reader/libclang.hpp"
#include "tags/args.hpp"
#include "tags/tag.hpp"
#include "version.hpp"

#include <clang-c/Index.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <set>
#include <utility>

// How the tags are found (SPIKES.md): libclang drops unknown attributes, so the reader tokenizes
// the file once and, for each declaration, parses the [[...]] groups where C++ puts the
// attributes of that declaration. Clang still warns once for each cookcc:: attribute it parsed;
// a warning that no tag found by the scan accounts for is a tag the scan cannot see, such as one
// written by a macro. A #pragma can turn these warnings off, so the reader also looks for such tags
// in the tokens and in the definitions of the macros.
namespace cookcc::reader
{
    namespace
    {
        using tags::Tag;

        struct Expansion
        {
            unsigned begin;
            unsigned end;
            std::string name;
        };

        /**
         * A declaration and the cookcc tags on it.
         */
        struct Tagged
        {
            CXCursor cursor;
            std::vector<Tag> tags;
        };

        /**
         * A class with cookcc tags on it or on its members.
         */
        struct GrammarClass
        {
            CXCursor cursor;
            std::vector<Tag> classTags;
            /** members with tags, in source order; enumerators come with their enum */
            std::vector<Tagged> members;
            /** for each enum among the members: its enumerators with their tags */
            std::vector<std::pair<CXCursor, std::vector<Tagged>>> enums;
        };

        bool
        hasCookccTags (const GrammarClass& c)
        {
            if (!c.classTags.empty ())
            {
                return true;
            }
            for (const Tagged& m : c.members)
            {
                if (!m.tags.empty ())
                {
                    return true;
                }
            }
            for (const auto& [e, enumerators] : c.enums)
            {
                for (const Tagged& t : enumerators)
                {
                    if (!t.tags.empty ())
                    {
                        return true;
                    }
                }
            }
            return false;
        }

        class Reader
        {
        public:
            Reader (Diagnostics& diags)
                : m_diags (diags)
            {
            }

            ~Reader ()
            {
                if (m_tu)
                {
                    clang_disposeTranslationUnit (m_tu);
                }
                if (m_index)
                {
                    clang_disposeIndex (m_index);
                }
            }

            bool read (const std::string& file, const std::vector<std::string>& clangArgs,
                       model::Grammar& grammar,
                       const std::vector<std::pair<std::string, std::string>>& unsaved);

        private:
            // --- positions and tokens
            SourcePos
            posOf (CXSourceLocation loc) const
            {
                CXFile f;
                unsigned line, column, offset;
                clang_getExpansionLocation (loc, &f, &line, &column, &offset);
                SourcePos pos;
                pos.file = (f && m_file && clang_File_isEqual (f, m_file))
                               ? m_fileName
                               : toString (clang_getFileName (f));
                pos.line = line;
                pos.column = column;
                pos.offset = offset;
                return pos;
            }

            unsigned
            offsetOf (CXSourceLocation loc) const
            {
                unsigned offset = 0;
                clang_getExpansionLocation (loc, nullptr, nullptr, nullptr, &offset);
                return offset;
            }

            bool
            inMainFile (CXCursor c) const
            {
                CXFile f = nullptr;
                clang_getExpansionLocation (clang_getCursorLocation (c), &f, nullptr, nullptr,
                                            nullptr);
                return f && clang_File_isEqual (f, m_file);
            }

            std::size_t
            tokenAt (unsigned offset) const
            {
                return (
                    std::size_t)(std::lower_bound (m_offsets.begin (), m_offsets.end (), offset) -
                                 m_offsets.begin ());
            }

            void tokenize ();
            void collectExpansions ();
            void collectNotCode ();
            bool writesTag (const std::string& macro, bool inGroup,
                            const std::map<std::string, CXCursor>& macros,
                            std::set<std::string>& seen) const;
            std::string macroAt (unsigned offset) const;

            // --- finding tags
            std::vector<Tag> parseGroups (std::size_t begin, std::size_t end, bool stopAtNonAttr);
            std::vector<Tag> tagsBeforeName (CXCursor c);
            std::vector<Tag> tagsAfterName (CXCursor c);
            std::vector<Tag> tagsBeforeExtent (CXCursor c);
            std::vector<Tag> memberTags (CXCursor c);

            void visitScope (CXCursor scope);
            void visitClass (CXCursor c);
            void visitOutside (CXCursor c);
            void findUnreadTags ();
            void checkUnreadTags ();

            // --- the model
            void build (const GrammarClass& gc, model::Grammar& g);
            void readTokenName (const Tag& tag, bool isTokens, model::StringValue& name);
            void buildTokens (const GrammarClass& gc, model::Grammar& g);
            void buildOption (const Tag& tag, model::Grammar& g);
            std::size_t addMethod (CXCursor c, model::Grammar& g);
            model::Type typeOf (CXType t, CXPrintingPolicy policy) const;
            void buildLex (const Tag& tag, std::size_t method, model::Grammar& g);
            void buildRule (const Tag& tag, std::size_t method, model::Grammar& g);
            void buildShortcut (const Tag& tag, model::Grammar& g);
            void buildIgnore (const Tag& tag, model::Grammar& g);
            void checkTokens (model::Grammar& g);

            void
            account (const std::vector<Tag>& tags)
            {
                for (const Tag& t : tags)
                {
                    m_accounted.insert ({t.scopePos.line, t.scopePos.column});
                }
            }

            void
            notHere (const std::vector<Tag>& tags, const char* where)
            {
                for (const Tag& t : tags)
                {
                    m_diags.error (t.pos, "'" + tags::tagName (t) + "' does not go on " + where);
                }
            }

            Diagnostics& m_diags;
            CXIndex m_index = nullptr;
            CXTranslationUnit m_tu = nullptr;
            CXFile m_file = nullptr;
            std::string m_fileName;
            std::vector<tags::Token> m_tokens;
            std::vector<unsigned> m_offsets;
            std::vector<Expansion> m_expansions;
            /** the macro definitions, and the uses of macros in the file, in order */
            std::vector<CXCursor> m_macros;
            /** the preprocessor lines, and what #if leaves out, as offsets */
            std::vector<std::pair<unsigned, unsigned>> m_notCode;
            /** line and column of the cookcc:: tags that the compiler or findUnreadTags () found */
            std::vector<SourcePos> m_tagWarnings;
            /** line and column of the "cookcc" token of every tag the scan found */
            std::set<std::pair<unsigned, unsigned>> m_accounted;
            std::vector<GrammarClass> m_classes;
            std::string m_tokenEnumCanonical;
            /** the generated base class with "::" after it, for its member types */
            std::string m_basePrefix;
            tags::ValueReader m_values{m_diags,
                                       [this] (unsigned offset) { return macroAt (offset); }};
        };

        void
        Reader::tokenize ()
        {
            std::size_t size = 0;
            clang_getFileContents (m_tu, m_file, &size);
            CXSourceRange range =
                clang_getRange (clang_getLocationForOffset (m_tu, m_file, 0),
                                clang_getLocationForOffset (m_tu, m_file, (unsigned)size));
            CXToken* toks = nullptr;
            unsigned n = 0;
            clang_tokenize (m_tu, range, &toks, &n);
            m_tokens.reserve (n);
            for (unsigned i = 0; i < n; ++i)
            {
                tags::Token t;
                switch (clang_getTokenKind (toks[i]))
                {
                    case CXToken_Punctuation:
                        t.kind = tags::TokenKind::Punctuation;
                        break;
                    case CXToken_Keyword:
                        t.kind = tags::TokenKind::Keyword;
                        break;
                    case CXToken_Identifier:
                        t.kind = tags::TokenKind::Identifier;
                        break;
                    case CXToken_Literal:
                        t.kind = tags::TokenKind::Literal;
                        break;
                    case CXToken_Comment:
                        t.kind = tags::TokenKind::Comment;
                        break;
                }
                t.text = toString (clang_getTokenSpelling (m_tu, toks[i]));
                t.pos = posOf (clang_getTokenLocation (m_tu, toks[i]));
                m_offsets.push_back (t.pos.offset);
                m_tokens.push_back (std::move (t));
            }
            clang_disposeTokens (m_tu, toks, n);
        }

        void
        Reader::collectExpansions ()
        {
            clang_visitChildren (
                clang_getTranslationUnitCursor (m_tu),
                [] (CXCursor c, CXCursor, CXClientData data)
                {
                    Reader* self = (Reader*)data;
                    if (c.kind == CXCursor_MacroExpansion && self->inMainFile (c))
                    {
                        CXSourceRange ext = clang_getCursorExtent (c);
                        self->m_expansions.push_back ({self->offsetOf (clang_getRangeStart (ext)),
                                                       self->offsetOf (clang_getRangeEnd (ext)),
                                                       toString (clang_getCursorSpelling (c))});
                        self->m_macros.push_back (c);
                    }
                    else if (c.kind == CXCursor_MacroDefinition)
                    {
                        self->m_macros.push_back (c);
                    }
                    return CXChildVisit_Continue;
                },
                this);
        }

        std::string
        Reader::macroAt (unsigned offset) const
        {
            for (const Expansion& x : m_expansions)
            {
                if (x.begin == offset)
                {
                    return x.name;
                }
            }
            return "";
        }

        // The cookcc tags in the attribute groups in tokens [begin, end). With stopAtNonAttr,
        // the scan stops at the first token that is not in a group or a comment.
        std::vector<Tag>
        Reader::parseGroups (std::size_t begin, std::size_t end, bool stopAtNonAttr)
        {
            std::vector<Tag> result;
            for (std::size_t i = begin; i < end && i < m_tokens.size ();)
            {
                if (m_tokens[i].kind == tags::TokenKind::Comment)
                {
                    ++i;
                    continue;
                }
                std::size_t groupEnd = tags::attributeGroupEnd (m_tokens, i);
                if (groupEnd == 0)
                {
                    if (stopAtNonAttr)
                    {
                        break;
                    }
                    ++i;
                    continue;
                }
                for (Tag& t : tags::parseAttributeGroup (m_tokens, i, groupEnd, m_diags))
                {
                    result.push_back (std::move (t));
                }
                i = groupEnd;
            }
            account (result);
            return result;
        }

        // Between the start of the extent and the name: the leading attributes of a member
        // declaration, and those after the class key of a class or enum.
        std::vector<Tag>
        Reader::tagsBeforeName (CXCursor c)
        {
            CXSourceRange ext = clang_getCursorExtent (c);
            std::size_t begin = tokenAt (offsetOf (clang_getRangeStart (ext)));
            std::size_t name = tokenAt (offsetOf (clang_getCursorLocation (c)));
            return parseGroups (begin, name, false);
        }

        // Right after the name: "void f [[...]] ()" and "A [[...]] = 1".
        std::vector<Tag>
        Reader::tagsAfterName (CXCursor c)
        {
            std::size_t name = tokenAt (offsetOf (clang_getCursorLocation (c)));
            return parseGroups (name + 1, m_tokens.size (), true);
        }

        // Right before the extent, scanning backward: where the leading attributes of a
        // declaration outside a class are.
        std::vector<Tag>
        Reader::tagsBeforeExtent (CXCursor c)
        {
            std::size_t end = tokenAt (offsetOf (clang_getRangeStart (clang_getCursorExtent (c))));
            std::size_t begin = end;
            while (begin > 0)
            {
                if (m_tokens[begin - 1].kind == tags::TokenKind::Comment)
                {
                    --begin;
                    continue;
                }
                // find the "[[" of a group that ends at begin
                if (begin < 2 || m_tokens[begin - 1].text != "]" || m_tokens[begin - 2].text != "]")
                {
                    break;
                }
                std::size_t open = begin;
                while (open > 0 && tags::attributeGroupEnd (m_tokens, open - 1) != begin)
                {
                    --open;
                }
                if (open == 0)
                {
                    break;
                }
                begin = open - 1;
            }
            return parseGroups (begin, end, false);
        }

        std::vector<Tag>
        Reader::memberTags (CXCursor c)
        {
            std::vector<Tag> tags = tagsBeforeName (c);
            for (Tag& t : tagsAfterName (c))
            {
                tags.push_back (std::move (t));
            }
            return tags;
        }

        void
        Reader::visitScope (CXCursor scope)
        {
            std::vector<CXCursor> children;
            clang_visitChildren (
                scope,
                [] (CXCursor c, CXCursor, CXClientData data)
                {
                    ((std::vector<CXCursor>*)data)->push_back (c);
                    return CXChildVisit_Continue;
                },
                &children);
            for (CXCursor c : children)
            {
                if (!inMainFile (c))
                {
                    continue;
                }
                switch (c.kind)
                {
                    case CXCursor_Namespace:
                    case CXCursor_LinkageSpec:
                        visitScope (c);
                        break;
                    case CXCursor_ClassDecl:
                    case CXCursor_StructDecl:
                    case CXCursor_ClassTemplate:
                    case CXCursor_ClassTemplatePartialSpecialization:
                        visitClass (c);
                        break;
                    case CXCursor_EnumDecl:
                    case CXCursor_FunctionDecl:
                    case CXCursor_FunctionTemplate:
                    case CXCursor_CXXMethod:
                    case CXCursor_Constructor:
                    case CXCursor_Destructor:
                    case CXCursor_VarDecl:
                        visitOutside (c);
                        break;
                    default:
                        break;
                }
            }
        }

        // A declaration outside any class: cookcc tags do not go there.
        void
        Reader::visitOutside (CXCursor c)
        {
            std::vector<Tag> tags = tagsBeforeExtent (c);
            for (Tag& t : memberTags (c))
            {
                tags.push_back (std::move (t));
            }
            bool outOfLine =
                (c.kind == CXCursor_CXXMethod || c.kind == CXCursor_Constructor ||
                 c.kind == CXCursor_Destructor ||
                 (c.kind == CXCursor_FunctionTemplate &&
                  clang_getCursorKind (clang_getCursorSemanticParent (c)) != CXCursor_Namespace &&
                  clang_getCursorKind (clang_getCursorSemanticParent (c)) !=
                      CXCursor_TranslationUnit));
            for (const Tag& t : tags)
            {
                if (outOfLine)
                {
                    m_diags.error (t.pos, "cookcc tags go on the declaration inside the class, not "
                                          "on an out-of-line definition");
                }
                else
                {
                    m_diags.error (t.pos, "'" + tags::tagName (t) +
                                              "' is outside a class; cookcc tags go on a grammar "
                                              "class and its members");
                }
            }
            if (c.kind == CXCursor_EnumDecl)
            {
                clang_visitChildren (
                    c,
                    [] (CXCursor e, CXCursor, CXClientData data)
                    {
                        Reader* self = (Reader*)data;
                        if (e.kind == CXCursor_EnumConstantDecl)
                        {
                            self->notHere (self->tagsAfterName (e),
                                           "an enumerator outside a class");
                        }
                        return CXChildVisit_Continue;
                    },
                    this);
            }
        }

        void
        Reader::visitClass (CXCursor c)
        {
            if (!clang_isCursorDefinition (c))
            {
                // a forward declaration: tags there are read nowhere
                notHere (tagsBeforeName (c), "a class declaration; put it on the class definition");
                return;
            }
            GrammarClass gc;
            gc.cursor = c;
            gc.classTags = tagsBeforeName (c);

            std::vector<CXCursor> children;
            clang_visitChildren (
                c,
                [] (CXCursor m, CXCursor, CXClientData data)
                {
                    ((std::vector<CXCursor>*)data)->push_back (m);
                    return CXChildVisit_Continue;
                },
                &children);
            for (CXCursor m : children)
            {
                if (!inMainFile (m))
                {
                    continue;
                }
                switch (m.kind)
                {
                    case CXCursor_ClassDecl:
                    case CXCursor_StructDecl:
                    case CXCursor_ClassTemplate:
                        visitClass (m);
                        break;
                    case CXCursor_EnumDecl:
                    {
                        gc.members.push_back ({m, tagsBeforeName (m)});
                        std::vector<CXCursor> constants;
                        clang_visitChildren (
                            m,
                            [] (CXCursor e, CXCursor, CXClientData data)
                            {
                                if (e.kind == CXCursor_EnumConstantDecl)
                                {
                                    ((std::vector<CXCursor>*)data)->push_back (e);
                                }
                                return CXChildVisit_Continue;
                            },
                            &constants);
                        std::vector<Tagged> enumerators;
                        for (CXCursor e : constants)
                        {
                            // "A [[...]]," and "A [[...]] = 1": right after the name, which
                            // for "A [[...]]," is past the extent (SPIKES.md, spike 1)
                            enumerators.push_back ({e, tagsAfterName (e)});
                        }
                        gc.enums.emplace_back (m, std::move (enumerators));
                        break;
                    }
                    case CXCursor_CXXMethod:
                    case CXCursor_FunctionTemplate:
                    case CXCursor_Constructor:
                    case CXCursor_Destructor:
                    case CXCursor_ConversionFunction:
                    case CXCursor_FieldDecl:
                    case CXCursor_VarDecl:
                    case CXCursor_TypedefDecl:
                    case CXCursor_TypeAliasDecl:
                    {
                        std::vector<Tag> tags = memberTags (m);
                        if (!tags.empty ())
                        {
                            gc.members.push_back ({m, std::move (tags)});
                        }
                        break;
                    }
                    default:
                        break;
                }
            }
            if (hasCookccTags (gc))
            {
                m_classes.push_back (std::move (gc));
            }
        }

        void
        Reader::collectNotCode ()
        {
            std::size_t size = 0;
            const char* text = clang_getFileContents (m_tu, m_file, &size);
            unsigned line = 0;
            for (std::size_t i = 0; text && i < m_tokens.size (); ++i)
            {
                if (m_tokens[i].kind == tags::TokenKind::Comment)
                {
                    continue;
                }
                if (m_tokens[i].text == "#" && m_tokens[i].pos.line != line)
                {
                    // a backslash at the end of the line continues it
                    std::size_t end = m_offsets[i];
                    for (std::size_t k = i; k < m_tokens.size () && m_offsets[k] <= end; ++k)
                    {
                        // so does a comment that goes on
                        end = std::max (end, m_offsets[k] + m_tokens[k].text.size ());
                        while (end < size && (text[end] != '\n' || text[end - 1] == '\\' ||
                                              (text[end - 1] == '\r' && text[end - 2] == '\\')))
                        {
                            ++end;
                        }
                    }
                    m_notCode.push_back ({m_offsets[i], (unsigned)end});
                }
                line = m_tokens[i].pos.line;
            }
            if (CXSourceRangeList* skipped = clang_getSkippedRanges (m_tu, m_file))
            {
                for (unsigned i = 0; i < skipped->count; ++i)
                {
                    m_notCode.push_back ({offsetOf (clang_getRangeStart (skipped->ranges[i])),
                                          offsetOf (clang_getRangeEnd (skipped->ranges[i]))});
                }
                clang_disposeSourceRangeList (skipped);
            }
        }

        // Whether a macro writes a cookcc tag, itself or with another macro. inGroup: it is used
        // between "[[" and "]]", so that "cookcc" alone is the start of a tag. macros: the
        // definitions at the place where it is used. seen: the macros that were looked at, since a
        // macro can name itself.
        bool
        Reader::writesTag (const std::string& macro, bool inGroup,
                           const std::map<std::string, CXCursor>& macros,
                           std::set<std::string>& seen) const
        {
            auto definition = macros.find (macro);
            if (definition == macros.end () || !seen.insert (macro).second)
            {
                return false;
            }
            CXToken* toks = nullptr;
            unsigned n = 0;
            clang_tokenize (m_tu, clang_getCursorExtent (definition->second), &toks, &n);
            bool found = false;
            std::string before;
            for (unsigned i = 0; i < n && !found; ++i)
            {
                std::string text = toString (clang_getTokenSpelling (m_tu, toks[i]));
                inGroup = inGroup ? !(text == "]" && before == "]") : text == "[" && before == "[";
                found = (inGroup && text == "cookcc") || writesTag (text, inGroup, macros, seen);
                before = text;
            }
            clang_disposeTokens (m_tu, toks, n);
            return found;
        }

        // The compiler warns about each tag, but a #pragma in the file or in one that it includes
        // can turn the warning off. This finds the tags that the scan did not read without it.
        void
        Reader::findUnreadTags ()
        {
            auto isCode = [this] (unsigned offset)
            {
                return std::none_of (m_notCode.begin (), m_notCode.end (), [offset] (const auto& r)
                                     { return r.first <= offset && offset < r.second; });
            };
            // offsets of the macros between "[[" and "]]", outside the arguments of a tag
            std::set<unsigned> inGroups;
            for (std::size_t i = 0; i < m_tokens.size ();)
            {
                std::size_t end = tags::attributeGroupEnd (m_tokens, i);
                if (end == 0 || !isCode (m_offsets[i]))
                {
                    ++i;
                    continue;
                }
                // errors in the tags that were read are reported already
                Diagnostics ignored;
                for (const Tag& t : tags::parseAttributeGroup (m_tokens, i, end, ignored))
                {
                    m_tagWarnings.push_back (t.scopePos);
                }
                int depth = 0;
                for (; i < end; ++i)
                {
                    depth += m_tokens[i].text == "(" ? 1 : m_tokens[i].text == ")" ? -1 : 0;
                    if (depth == 0)
                    {
                        inGroups.insert (m_offsets[i]);
                    }
                }
            }
            std::map<std::string, CXCursor> macros;
            for (CXCursor c : m_macros)
            {
                std::string name = toString (clang_getCursorSpelling (c));
                if (c.kind == CXCursor_MacroDefinition)
                {
                    macros[name] = c;
                    continue;
                }
                SourcePos pos = posOf (clang_getCursorLocation (c));
                std::set<std::string> seen;
                if (isCode (pos.offset) &&
                    writesTag (name, inGroups.count (pos.offset) > 0, macros, seen))
                {
                    m_tagWarnings.push_back (pos);
                }
            }
        }

        void
        Reader::checkUnreadTags ()
        {
            std::set<std::pair<unsigned, unsigned>> reported;
            for (const SourcePos& w : m_tagWarnings)
            {
                // a macro that writes two tags gives two warnings at the same place
                if (m_accounted.count ({w.line, w.column}) ||
                    !reported.insert ({w.line, w.column}).second)
                {
                    continue;
                }
                std::string macro = macroAt (w.offset);
                if (!macro.empty ())
                {
                    m_diags.error (w, "a cookcc tag written by the macro '" + macro +
                                          "' cannot be read; write the [[cookcc::...]] tag itself");
                }
                else
                {
                    m_diags.error (w, "a cookcc tag where cookcc-cpp does not read tags; tags go "
                                      "on a grammar class, its token enum and enumerators, and "
                                      "the declarations of its member functions");
                }
            }
        }

        bool
        Reader::read (const std::string& file, const std::vector<std::string>& clangArgs,
                      model::Grammar& grammar,
                      const std::vector<std::pair<std::string, std::string>>& unsaved)
        {
            m_fileName = file;
            std::vector<std::string> args = clangCommandLine (clangArgs);
            std::vector<const char*> argv;
            for (const std::string& a : args)
            {
                argv.push_back (a.c_str ());
            }
            std::vector<CXUnsavedFile> files;
            for (const auto& [path, contents] : unsaved)
            {
                files.push_back (
                    {path.c_str (), contents.c_str (), (unsigned long)contents.size ()});
            }
            m_index = clang_createIndex (0, 0);
            CXErrorCode err = clang_parseTranslationUnit2 (
                m_index, file.c_str (), argv.data (), (int)argv.size (), files.data (),
                (unsigned)files.size (),
                CXTranslationUnit_DetailedPreprocessingRecord |
                    CXTranslationUnit_SkipFunctionBodies,
                &m_tu);
            if (err != CXError_Success || !m_tu)
            {
                m_diags.error ({file}, "cannot parse the file (libclang error " +
                                           std::to_string ((int)err) + ")");
                return false;
            }
            m_file = clang_getFile (m_tu, file.c_str ());

            // C++ errors make the types unreliable (an unknown type becomes int): stop on them
            for (unsigned i = 0, n = clang_getNumDiagnostics (m_tu); i < n; ++i)
            {
                CXDiagnostic d = clang_getDiagnostic (m_tu, i);
                CXDiagnosticSeverity severity = clang_getDiagnosticSeverity (d);
                SourcePos pos = posOf (clang_getDiagnosticLocation (d));
                std::string message = toString (clang_getDiagnosticSpelling (d));
                if (severity >= CXDiagnostic_Error)
                {
                    m_diags.error (pos, message);
                }
                else if (toString (clang_getDiagnosticOption (d, nullptr)) ==
                             "-Wunknown-attributes" &&
                         message.find ("'cookcc::") != std::string::npos && pos.file == m_fileName)
                {
                    m_tagWarnings.push_back (pos);
                }
                clang_disposeDiagnostic (d);
            }
            if (m_diags.hasErrors ())
            {
                return false;
            }

            tokenize ();
            collectExpansions ();
            collectNotCode ();
            visitScope (clang_getTranslationUnitCursor (m_tu));
            findUnreadTags ();
            checkUnreadTags ();

            if (m_classes.empty ())
            {
                if (!m_diags.hasErrors ())
                {
                    m_diags.error ({file}, "no grammar class: put [[cookcc::option]] on the class, "
                                           "or cookcc tags on its members");
                }
                return false;
            }
            for (std::size_t i = 1; i < m_classes.size (); ++i)
            {
                m_diags.error (posOf (clang_getCursorLocation (m_classes[i].cursor)),
                               "a second grammar class '" +
                                   toString (clang_getCursorSpelling (m_classes[i].cursor)) +
                                   "'; one file holds one grammar class, and the first is '" +
                                   toString (clang_getCursorSpelling (m_classes[0].cursor)) +
                                   "' at " +
                                   posOf (clang_getCursorLocation (m_classes[0].cursor)).str ());
            }
            build (m_classes[0], grammar);
            return !m_diags.hasErrors ();
        }

        void
        Reader::build (const GrammarClass& gc, model::Grammar& g)
        {
            CXCursor c = gc.cursor;
            g.className = toString (clang_getCursorSpelling (c));
            g.pos = posOf (clang_getCursorLocation (c));
            {
                CXPrintingPolicy policy = clang_getCursorPrintingPolicy (c);
                g.qualifiedName =
                    toString (clang_getFullyQualifiedName (clang_getCursorType (c), policy, 0));
                clang_PrintingPolicy_dispose (policy);
            }
            if (g.qualifiedName.empty ())
            {
                g.qualifiedName = g.className;
            }
            {
                CXCursor top = c;
                for (CXCursor p = clang_getCursorLexicalParent (c);
                     !clang_Cursor_isNull (p) && p.kind != CXCursor_TranslationUnit &&
                     p.kind != CXCursor_InvalidFile;
                     p = clang_getCursorLexicalParent (p))
                {
                    top = p;
                }
                g.topLevelPos = posOf (clang_getRangeStart (clang_getCursorExtent (top)));
            }
            if (c.kind != CXCursor_ClassDecl && c.kind != CXCursor_StructDecl)
            {
                m_diags.error (g.pos, "a grammar class cannot be a template");
                return;
            }

            for (const Tag& tag : gc.classTags)
            {
                if (tag.name == "option")
                {
                    buildOption (tag, g);
                }
                else
                {
                    notHere ({tag}, "a class");
                }
            }

            buildTokens (gc, g);

            for (const Tagged& m : gc.members)
            {
                if (m.cursor.kind == CXCursor_EnumDecl)
                {
                    continue;
                }
                std::vector<Tag> actionTags;
                for (const Tag& tag : m.tags)
                {
                    if (tag.name == "shortcut")
                    {
                        buildShortcut (tag, g);
                    }
                    else if (tag.name == "ignore")
                    {
                        buildIgnore (tag, g);
                    }
                    else if (tag.name == "lex" || tag.name == "rule")
                    {
                        actionTags.push_back (tag);
                    }
                    else if (tag.name == "option" || tag.name == "tokens" || tag.name == "left" ||
                             tag.name == "token_name" || tag.name == "right" ||
                             tag.name == "nonassoc" || tag.name == "group")
                    {
                        notHere ({tag}, "a member function");
                    }
                    else
                    {
                        m_diags.error (tag.pos, "unknown tag '" + tags::tagName (tag) + "'");
                    }
                }
                if (actionTags.empty ())
                {
                    continue;
                }

                const char* notMethod = nullptr;
                switch (m.cursor.kind)
                {
                    case CXCursor_CXXMethod:
                        break;
                    case CXCursor_FunctionTemplate:
                        m_diags.error (posOf (clang_getCursorLocation (m.cursor)),
                                       "an action cannot be a template: '" +
                                           toString (clang_getCursorSpelling (m.cursor)) + "'");
                        continue;
                    case CXCursor_Constructor:
                        notMethod = "a constructor";
                        break;
                    case CXCursor_Destructor:
                        notMethod = "a destructor";
                        break;
                    case CXCursor_ConversionFunction:
                        notMethod = "a conversion function";
                        break;
                    case CXCursor_TypedefDecl:
                    case CXCursor_TypeAliasDecl:
                        notMethod = "a type alias";
                        break;
                    default:
                        notMethod = "a data member";
                        break;
                }
                if (notMethod)
                {
                    for (const Tag& tag : actionTags)
                    {
                        m_diags.error (tag.pos, "'" + tags::tagName (tag) +
                                                    "' goes on a member function, not on " +
                                                    notMethod);
                    }
                    continue;
                }

                if (!g.options.base.empty ())
                {
                    m_basePrefix = g.options.base + "<" + g.qualifiedName + ">::";
                }
                std::size_t method = addMethod (m.cursor, g);
                for (const Tag& tag : actionTags)
                {
                    if (tag.name == "lex")
                    {
                        buildLex (tag, method, g);
                    }
                    else
                    {
                        buildRule (tag, method, g);
                    }
                }
            }

            checkTokens (g);
            if (g.lexes.empty () && g.rules.empty () && !m_diags.hasErrors ())
            {
                m_diags.error (g.pos, "the grammar class '" + g.className +
                                          "' has no [[cookcc::lex]] or [[cookcc::rule]] tags");
            }
        }

        void
        Reader::readTokenName (const Tag& tag, bool isTokens, model::StringValue& name)
        {
            if (!isTokens)
            {
                m_diags.error (tag.pos, "'" + tags::tagName (tag) +
                                            "' is on an enumerator of an enum without "
                                            "[[cookcc::tokens]]");
                return;
            }
            tags::BoundArgs bound;
            if (tag.bad || !tags::bindArguments (tag, {{"name", true}}, bound, m_diags) ||
                !m_values.string (*bound.get ("name"), "name", name))
            {
                return;
            }
            if (name.text.empty ())
            {
                m_diags.error (name.pos, "the token name is empty");
            }
            for (char c : name.text)
            {
                if ((unsigned char)c < 0x20 || c == 0x7f)
                {
                    m_diags.error (name.pos, "a token name cannot have control characters");
                    break;
                }
            }
        }

        void
        Reader::buildTokens (const GrammarClass& gc, model::Grammar& g)
        {
            for (const auto& [e, enumerators] : gc.enums)
            {
                const std::vector<Tag>* enumTags = nullptr;
                for (const Tagged& m : gc.members)
                {
                    if (clang_equalCursors (m.cursor, e))
                    {
                        enumTags = &m.tags;
                    }
                }
                bool isTokens = false;
                for (const Tag& tag : *enumTags)
                {
                    if (tag.name == "tokens")
                    {
                        tags::BoundArgs bound;
                        tags::bindArguments (tag, {}, bound, m_diags);
                        isTokens = true;
                    }
                    else if (tag.name == "lex" || tag.name == "rule" || tag.name == "option" ||
                             tag.name == "shortcut" || tag.name == "ignore" || tag.name == "left" ||
                             tag.name == "token_name" || tag.name == "right" ||
                             tag.name == "nonassoc" || tag.name == "group")
                    {
                        notHere ({tag}, "an enum");
                    }
                    else
                    {
                        m_diags.error (tag.pos, "unknown tag '" + tags::tagName (tag) + "'");
                    }
                }

                CXPrintingPolicy policy = clang_getCursorPrintingPolicy (e);
                std::string enumName =
                    toString (clang_getFullyQualifiedName (clang_getCursorType (e), policy, 0));
                clang_PrintingPolicy_dispose (policy);

                if (isTokens && !g.tokenEnum.empty ())
                {
                    m_diags.error (posOf (clang_getCursorLocation (e)),
                                   "a second token enum '" + enumName + "'; the first is '" +
                                       g.tokenEnum + "' at " + g.tokenEnumPos.str ());
                    isTokens = false;
                }
                if (isTokens)
                {
                    g.tokenEnum = enumName;
                    g.tokenEnumScoped = clang_EnumDecl_isScoped (e) != 0;
                    g.tokenEnumPos = posOf (clang_getCursorLocation (e));
                    m_tokenEnumCanonical = toString (
                        clang_getTypeSpelling (clang_getCanonicalType (clang_getCursorType (e))));
                }

                for (const Tagged& en : enumerators)
                {
                    const Tag* level = nullptr;
                    model::StringValue readable;
                    for (const Tag& tag : en.tags)
                    {
                        if (tag.name == "token_name")
                        {
                            readTokenName (tag, isTokens, readable);
                            continue;
                        }
                        if (tag.name == "left" || tag.name == "right" || tag.name == "nonassoc" ||
                            tag.name == "group")
                        {
                            tags::BoundArgs bound;
                            tags::bindArguments (tag, {}, bound, m_diags);
                            if (!isTokens)
                            {
                                m_diags.error (tag.pos, "'" + tags::tagName (tag) +
                                                            "' is on an enumerator of an enum "
                                                            "without [[cookcc::tokens]]");
                            }
                            else if (level)
                            {
                                m_diags.error (tag.pos,
                                               "a second precedence tag on '" +
                                                   toString (clang_getCursorSpelling (en.cursor)) +
                                                   "'");
                            }
                            else
                            {
                                level = &tag;
                            }
                        }
                        else if (tag.name == "lex" || tag.name == "rule" || tag.name == "option" ||
                                 tag.name == "shortcut" || tag.name == "ignore" ||
                                 tag.name == "tokens")
                        {
                            notHere ({tag}, "an enumerator");
                        }
                        else
                        {
                            m_diags.error (tag.pos, "unknown tag '" + tags::tagName (tag) + "'");
                        }
                    }
                    if (!isTokens)
                    {
                        continue;
                    }
                    if (g.tokenGroups.empty () || level)
                    {
                        model::TokenGroup group;
                        if (level)
                        {
                            group.pos = level->pos;
                            group.assoc = level->name == "left"    ? model::Assoc::Left
                                          : level->name == "right" ? model::Assoc::Right
                                                                   : model::Assoc::Nonassoc;
                        }
                        g.tokenGroups.push_back (std::move (group));
                    }
                    model::Token token;
                    token.name = toString (clang_getCursorSpelling (en.cursor));
                    token.value = clang_getEnumConstantDeclValue (en.cursor);
                    token.readable = readable.text;
                    token.pos = posOf (clang_getCursorLocation (en.cursor));
                    if (token.name == "error")
                    {
                        m_diags.error (token.pos, "'error' is the error token of the grammar and "
                                                  "cannot be a token name");
                    }
                    g.tokenGroups.back ().tokens.push_back (std::move (token));
                }
            }
        }

        void
        Reader::buildOption (const Tag& tag, model::Grammar& g)
        {
            if (tag.bad)
            {
                return;
            }
            if (!g.options.pos.file.empty ())
            {
                m_diags.error (tag.pos, "a second [[cookcc::option]]; the first is at " +
                                            g.options.pos.str ());
                return;
            }
            g.options.pos = tag.pos;
            for (const tags::Argument& arg : tag.args)
            {
                const std::string& name = arg.name;
                const tags::Value& v = arg.value;
                if (name.empty ())
                {
                    m_diags.error (v.pos, "the arguments of [[cookcc::option]] are named, such as "
                                          "lexer_table = \"ecs\"");
                }
                else if (name == "lexer_table" || name == "parser_table")
                {
                    std::string table;
                    if (m_values.name (v, name, table))
                    {
                        bool lexer = name == "lexer_table";
                        if (table != "ecs" && table != "compressed" && (!lexer || table != "full"))
                        {
                            m_diags.error (v.pos, "'" + name + "' must be " +
                                                      (lexer ? "ecs, full or compressed"
                                                             : "ecs or compressed") +
                                                      ", not '" + table + "'");
                        }
                        else
                        {
                            (lexer ? g.options.lexerTable : g.options.parserTable) = table;
                        }
                    }
                }
                else if (name == "line_mode")
                {
                    m_values.boolean (v, name, g.options.lineMode);
                }
                else if (name == "bol")
                {
                    m_values.boolean (v, name, g.options.bol);
                }
                else if (name == "warn_backup")
                {
                    m_values.boolean (v, name, g.options.warnBackup);
                }
                else if (name == "long_tokens")
                {
                    m_values.boolean (v, name, g.options.longTokens);
                }
                else if (name == "yywrap")
                {
                    m_values.boolean (v, name, g.options.yywrap);
                }
                else if (name == "position")
                {
                    m_values.boolean (v, name, g.options.position);
                }
                else if (name == "utf8")
                {
                    m_values.boolean (v, name, g.options.utf8);
                }
                else if (name == "recovery")
                {
                    m_values.boolean (v, name, g.options.recovery);
                }
                else if (name == "start")
                {
                    m_values.name (v, name, g.options.start);
                }
                else if (name == "base")
                {
                    m_values.name (v, name, g.options.base);
                }
                else if (name == "output")
                {
                    m_values.string (v, name, g.options.output);
                }
                else if (name == "unicode")
                {
                    m_diags.error (arg.namePos, "option 'unicode' is for UTF-16 text in Java; for "
                                                "UTF-8 text, use utf8 = true");
                }
                else if (name == "token_class" || name == "rt")
                {
                    m_diags.error (arg.namePos,
                                   "option '" + name + "' is not supported yet in cookcc-cpp");
                }
                else
                {
                    m_diags.error (arg.namePos,
                                   "unknown option '" + name +
                                       "'; the options are base, bol, lexer_table, line_mode, "
                                       "long_tokens, output, parser_table, position, recovery, "
                                       "start, utf8, warn_backup and yywrap");
                }
            }
        }

        model::Type
        Reader::typeOf (CXType t, CXPrintingPolicy policy) const
        {
            model::Type type;
            if (t.kind == CXType_LValueReference)
            {
                type.ref = model::Type::Ref::LValue;
            }
            else if (t.kind == CXType_RValueReference)
            {
                type.ref = model::Type::Ref::RValue;
            }
            CXType value = clang_getNonReferenceType (t);
            type.isConst = clang_isConstQualifiedType (value) != 0;
            CXType bare = clang_getUnqualifiedType (value);
            CXType canonical = clang_getCanonicalType (bare);
            // A deduced auto keeps the sugar of what it was deduced from, such as the member
            // typedef size_type, which is not a valid name outside its class: spell the
            // canonical type instead.
            type.spelling = toString (clang_getFullyQualifiedName (
                bare.kind == CXType_Auto ? canonical : bare, policy, 0));
            type.canonical = toString (clang_getTypeSpelling (canonical));
            if (canonical.kind == CXType_Void)
            {
                type.kind = model::Type::Kind::Void;
            }
            else if (canonical.kind == CXType_Int)
            {
                type.kind = model::Type::Kind::Int;
            }
            else if (!m_tokenEnumCanonical.empty () && type.canonical == m_tokenEnumCanonical)
            {
                type.kind = model::Type::Kind::TokenEnum;
            }
            else if (!m_basePrefix.empty () && type.canonical == m_basePrefix + "ASTNode")
            {
                type.kind = model::Type::Kind::Node;
                type.spelling = "ASTNode";
            }
            else if (!m_basePrefix.empty () && type.canonical == m_basePrefix + "ASTListNode")
            {
                type.kind = model::Type::Kind::ListNode;
                type.spelling = "ASTListNode";
            }
            else if (!m_basePrefix.empty () && type.canonical == m_basePrefix + "YYValue")
            {
                type.kind = model::Type::Kind::AnyValue;
                type.spelling = "YYValue";
            }
            return type;
        }

        std::size_t
        Reader::addMethod (CXCursor c, model::Grammar& g)
        {
            model::Method m;
            m.name = toString (clang_getCursorSpelling (c));
            m.pos = posOf (clang_getCursorLocation (c));
            m.isStatic = clang_CXXMethod_isStatic (c) != 0;
            CXPrintingPolicy policy = clang_getCursorPrintingPolicy (c);
            m.result = typeOf (clang_getCursorResultType (c), policy);
            int n = clang_Cursor_getNumArguments (c);
            for (int i = 0; i < n; ++i)
            {
                CXCursor a = clang_Cursor_getArgument (c, (unsigned)i);
                model::Param p;
                p.name = toString (clang_getCursorSpelling (a));
                p.type = typeOf (clang_getCursorType (a), policy);
                p.pos = posOf (clang_getCursorLocation (a));
                m.params.push_back (std::move (p));
            }
            clang_PrintingPolicy_dispose (policy);
            g.methods.push_back (std::move (m));
            return g.methods.size () - 1;
        }

        void
        Reader::buildLex (const Tag& tag, std::size_t method, model::Grammar& g)
        {
            if (tag.bad)
            {
                return;
            }
            tags::BoundArgs bound;
            if (!tags::bindArguments (
                    tag, {{"pattern", true}, {"token", false}, {"state", false}, {"nocase", false}},
                    bound, m_diags))
            {
                return;
            }
            model::Lex lex;
            lex.id = (unsigned)g.lexes.size ();
            lex.method = method;
            lex.pos = tag.pos;
            bool ok = m_values.string (*bound.get ("pattern"), "pattern", lex.pattern);
            if (ok && lex.pattern.text.empty ())
            {
                m_diags.error (lex.pattern.pos, "the pattern is empty");
                ok = false;
            }
            if (const tags::Value* v = bound.get ("token"))
            {
                ok = m_values.tokenRef (*v, "token", lex.token) && ok;
            }
            if (const tags::Value* v = bound.get ("state"))
            {
                ok = m_values.words (*v, "state", lex.states) && ok;
            }
            if (lex.states.empty ())
            {
                lex.states.push_back ("INITIAL");
            }
            if (const tags::Value* v = bound.get ("nocase"))
            {
                ok = m_values.boolean (*v, "nocase", lex.nocase) && ok;
            }

            const model::Method& m = g.methods[method];
            if (!m.params.empty ())
            {
                m_diags.error (m.params[0].pos, "the lex action '" + m.name +
                                                    "' takes parameters; a lex action takes none");
                ok = false;
            }
            model::Type::Kind result = m.result.kind;
            if (lex.token.kind == model::TokenRef::Kind::None)
            {
                if (result == model::Type::Kind::Void)
                {
                    lex.action = model::LexAction::Continue;
                }
                else if (result == model::Type::Kind::Int || result == model::Type::Kind::TokenEnum)
                {
                    lex.action = model::LexAction::ReturnToken;
                }
                else
                {
                    m_diags.error (m.pos, "the lex action '" + m.name + "' returns '" +
                                              m.result.spelling + "' but its tag at " +
                                              tag.pos.str () +
                                              " has no token =; without token =, a lex action "
                                              "returns void, int or the token enum");
                    ok = false;
                }
            }
            else
            {
                lex.action = result == model::Type::Kind::Void ? model::LexAction::Token
                                                               : model::LexAction::TokenWithValue;
            }
            if (ok)
            {
                g.lexes.push_back (std::move (lex));
            }
        }

        void
        Reader::buildRule (const Tag& tag, std::size_t method, model::Grammar& g)
        {
            if (tag.bad)
            {
                return;
            }
            tags::BoundArgs bound;
            if (!tags::bindArguments (
                    tag, {{"lhs", true}, {"rhs", true}, {"args", false}, {"precedence", false}},
                    bound, m_diags))
            {
                return;
            }
            model::Rule rule;
            rule.id = (unsigned)g.rules.size ();
            rule.method = method;
            rule.pos = tag.pos;
            rule.lhsPos = bound.get ("lhs")->pos;
            bool ok = m_values.name (*bound.get ("lhs"), "lhs", rule.lhs);
            ok = m_values.string (*bound.get ("rhs"), "rhs", rule.rhs) && ok;
            if (const tags::Value* v = bound.get ("precedence"))
            {
                ok = m_values.tokenRef (*v, "precedence", rule.precedence) && ok;
                if (rule.precedence.kind == model::TokenRef::Kind::Eof ||
                    rule.precedence.kind == model::TokenRef::Kind::Error)
                {
                    m_diags.error (v->pos, "'precedence' must be a token with a precedence, not '" +
                                               rule.precedence.text + "'");
                    ok = false;
                }
            }

            const model::Method& m = g.methods[method];
            const tags::Value* argsValue = bound.get ("args");
            if (argsValue)
            {
                ok = m_values.intList (*argsValue, "args", rule.args) && ok;
            }
            else
            {
                // no args: the parameters take the RHS symbols in order, as in Java
                for (std::size_t i = 0; i < m.params.size (); ++i)
                {
                    rule.args.push_back ((int)i + 1);
                }
            }
            if (ok && rule.args.size () != m.params.size ())
            {
                m_diags.error (argsValue ? argsValue->pos : tag.pos,
                               "'" + m.name + "' takes " + std::to_string (m.params.size ()) +
                                   (m.params.size () == 1 ? " parameter" : " parameters") +
                                   " but args gives " + std::to_string (rule.args.size ()));
                ok = false;
            }
            if (ok)
            {
                int symbols = tags::countRhsSymbols (rule.rhs.text);
                for (int a : rule.args)
                {
                    if (a < 1 || (symbols >= 0 && a > symbols))
                    {
                        std::string has = std::to_string (symbols < 0 ? 0 : symbols) +
                                          (symbols == 1 ? " symbol" : " symbols");
                        if (argsValue)
                        {
                            m_diags.error (argsValue->pos,
                                           "args position " + std::to_string (a) +
                                               " is out of range: the rule's right hand side has " +
                                               has);
                        }
                        else
                        {
                            m_diags.error (tag.pos, "'" + m.name + "' has " +
                                                        std::to_string (m.params.size ()) +
                                                        " parameters but the rule has " + has +
                                                        "; without args =, the symbols are passed "
                                                        "in order");
                        }
                        ok = false;
                        break;
                    }
                }
            }

            switch (m.result.kind)
            {
                case model::Type::Kind::Void:
                    rule.action = model::RuleAction::NoValue;
                    break;
                case model::Type::Kind::Int:
                    rule.action = model::RuleAction::EndParse;
                    break;
                default:
                    rule.action = model::RuleAction::Value;
                    break;
            }
            if (ok)
            {
                g.rules.push_back (std::move (rule));
            }
        }

        void
        Reader::buildShortcut (const Tag& tag, model::Grammar& g)
        {
            if (tag.bad)
            {
                return;
            }
            tags::BoundArgs bound;
            if (!tags::bindArguments (tag, {{"name", true}, {"pattern", true}}, bound, m_diags))
            {
                return;
            }
            model::Shortcut s;
            s.pos = tag.pos;
            bool ok = m_values.name (*bound.get ("name"), "name", s.name);
            ok = m_values.string (*bound.get ("pattern"), "pattern", s.pattern) && ok;
            if (!ok)
            {
                return;
            }
            for (const model::Shortcut& other : g.shortcuts)
            {
                if (other.name == s.name)
                {
                    m_diags.error (bound.get ("name")->pos, "a second shortcut '" + s.name +
                                                                "'; the first is at " +
                                                                other.pos.str ());
                    return;
                }
            }
            g.shortcuts.push_back (std::move (s));
        }

        void
        Reader::buildIgnore (const Tag& tag, model::Grammar& g)
        {
            if (tag.bad)
            {
                return;
            }
            tags::BoundArgs bound;
            if (!tags::bindArguments (tag, {{"list", false}, {"capture", false}}, bound, m_diags))
            {
                return;
            }
            model::Ignore ignore;
            ignore.pos = tag.pos;
            bool ok = true;
            if (const tags::Value* v = bound.get ("list"))
            {
                ok = m_values.words (*v, "list", ignore.list);
            }
            if (const tags::Value* v = bound.get ("capture"))
            {
                ok = m_values.words (*v, "capture", ignore.capture) && ok;
            }
            if (ok && ignore.list.empty () && ignore.capture.empty ())
            {
                m_diags.error (tag.pos, "[[cookcc::ignore]] needs list = or capture =");
                ok = false;
            }
            if (ok)
            {
                g.ignores.push_back (std::move (ignore));
            }
        }

        // Token names in token = and precedence = must be enumerators of the token enum.
        void
        Reader::checkTokens (model::Grammar& g)
        {
            auto check = [&] (const model::TokenRef& ref, const char* arg)
            {
                if (ref.kind != model::TokenRef::Kind::Name)
                {
                    return;
                }
                if (g.tokenEnum.empty ())
                {
                    m_diags.error (ref.pos, std::string (arg) + " = " + ref.text +
                                                " needs a token enum with [[cookcc::tokens]]");
                }
                else if (!g.findToken (ref.text))
                {
                    m_diags.error (ref.pos, "'" + ref.text + "' is not a token of " + g.tokenEnum);
                }
            };
            for (const model::Lex& lex : g.lexes)
            {
                check (lex.token, "token");
            }
            for (const model::Rule& rule : g.rules)
            {
                check (rule.precedence, "precedence");
            }
        }
    }

#ifdef __APPLE__
    static std::string
    macSdk ()
    {
        std::string path;
        if (std::FILE* pipe = ::popen ("xcrun --show-sdk-path 2>/dev/null", "r"))
        {
            for (int c; (c = std::fgetc (pipe)) != EOF && c != '\n';)
            {
                path += (char)c;
            }
            ::pclose (pipe);
        }
        return path;
    }
#endif

    std::vector<std::string>
    clangCommandLine (const std::vector<std::string>& userArgs)
    {
        std::vector<std::string> args = {"-x", "c++"};
        bool hasStd = false;
        for (const std::string& a : userArgs)
        {
            if (a.rfind ("-std=", 0) == 0)
            {
                hasStd = true;
            }
        }
        if (!hasStd)
        {
            args.push_back ("-std=c++17");
        }
#ifdef __APPLE__
        std::error_code ec;
        if (std::find (userArgs.begin (), userArgs.end (), "-resource-dir") == userArgs.end () &&
            *CLANG_RESOURCE_DIR && std::filesystem::is_directory (CLANG_RESOURCE_DIR, ec))
        {
            args.push_back ("-resource-dir");
            args.push_back (CLANG_RESOURCE_DIR);
        }
        // the compiler driver of Xcode finds the SDK by itself, but libclang does not
        if (std::find (userArgs.begin (), userArgs.end (), "-isysroot") == userArgs.end () &&
            !std::getenv ("SDKROOT"))
        {
            static const std::string SDK = macSdk ();
            if (!SDK.empty ())
            {
                args.push_back ("-isysroot");
                args.push_back (SDK);
            }
        }
#endif
        args.insert (args.end (), userArgs.begin (), userArgs.end ());
        // after the user's flags, so that a -Wno-unknown-attributes or -Werror there cannot turn
        // off the warnings that find tags written by macros (SPIKES.md, spike 3)
        args.push_back ("-D__COOKCC__");
        args.push_back ("-Wunknown-attributes");
        args.push_back ("-Wno-error=unknown-attributes");
        return args;
    }

    bool
    readGrammar (const std::string& file, const std::vector<std::string>& clangArgs,
                 model::Grammar& grammar, Diagnostics& diags,
                 const std::vector<std::pair<std::string, std::string>>& unsaved)
    {
        Reader reader (diags);
        return reader.read (file, clangArgs, grammar, unsaved);
    }
}

namespace cookcc::reader
{
    EarlyOptions
    findEarlyOptions (const std::string& file, const std::vector<std::string>& clangArgs)
    {
        std::vector<std::string> args = clangCommandLine (clangArgs);
        std::vector<const char*> argv;
        for (const std::string& a : args)
        {
            argv.push_back (a.c_str ());
        }
        CXIndex index = clang_createIndex (0, 0);
        CXTranslationUnit tu = nullptr;
        // only the tokens of the file are needed, and its #include of the generated header may
        // not resolve yet
        clang_parseTranslationUnit2 (
            index, file.c_str (), argv.data (), (int)argv.size (), nullptr, 0,
            CXTranslationUnit_SingleFileParse | CXTranslationUnit_SkipFunctionBodies |
                CXTranslationUnit_DetailedPreprocessingRecord,
            &tu);
        EarlyOptions options;
        CXFile f = tu ? clang_getFile (tu, file.c_str ()) : nullptr;
        if (f)
        {
            std::size_t size = 0;
            clang_getFileContents (tu, f, &size);
            CXSourceRange range =
                clang_getRange (clang_getLocationForOffset (tu, f, 0),
                                clang_getLocationForOffset (tu, f, (unsigned)size));
            CXToken* toks = nullptr;
            unsigned n = 0;
            clang_tokenize (tu, range, &toks, &n);
            // what #if leaves out; for a macro that an #include may define, nothing is left out
            std::vector<std::pair<unsigned, unsigned>> skipped;
            auto offsetOf = [] (CXSourceLocation loc)
            {
                unsigned offset = 0;
                clang_getExpansionLocation (loc, nullptr, nullptr, nullptr, &offset);
                return offset;
            };
            if (CXSourceRangeList* ranges = clang_getSkippedRanges (tu, f))
            {
                for (unsigned i = 0; i < ranges->count; ++i)
                {
                    skipped.push_back ({offsetOf (clang_getRangeStart (ranges->ranges[i])),
                                        offsetOf (clang_getRangeEnd (ranges->ranges[i]))});
                }
                clang_disposeSourceRangeList (ranges);
            }
            std::vector<std::string> t;
            t.reserve (n);
            for (unsigned i = 0; i < n; ++i)
            {
                const unsigned offset = offsetOf (clang_getTokenLocation (tu, toks[i]));
                if (std::any_of (skipped.begin (), skipped.end (), [offset] (const auto& r)
                                 { return r.first <= offset && offset < r.second; }))
                {
                    continue;
                }
                t.push_back (toString (clang_getTokenSpelling (tu, toks[i])));
            }
            clang_disposeTokens (tu, toks, n);

            auto unquote = [] (const std::string& s)
            {
                if (s.size () < 2 || s.front () != '"' || s.back () != '"')
                {
                    return s;
                }
                std::string out;
                for (std::size_t k = 1; k + 1 < s.size (); ++k)
                {
                    if (s[k] == '\\' && k + 2 < s.size ())
                    {
                        ++k;
                    }
                    out += s[k];
                }
                return out;
            };
            for (std::size_t i = 0; i + 1 < t.size (); ++i)
            {
                if (t[i] != "option" || t[i + 1] != "(")
                {
                    continue;
                }
                // cookcc::option, or option in [[using cookcc: ...]]
                bool tag = i >= 2 && t[i - 1] == "::" && t[i - 2] == "cookcc";
                for (std::size_t j = i; !tag && j > 0 && t[j] != "[" && t[j] != "]"; --j)
                {
                    tag = t[j] == ":" && j >= 2 && t[j - 1] == "cookcc" && t[j - 2] == "using";
                }
                if (!tag)
                {
                    continue;
                }
                int depth = 0;
                for (std::size_t j = i + 1; j < t.size (); ++j)
                {
                    if (t[j] == "(")
                    {
                        ++depth;
                    }
                    else if (t[j] == ")" && --depth == 0)
                    {
                        break;
                    }
                    else if (depth == 1 && j + 2 < t.size () && t[j + 1] == "=")
                    {
                        if (t[j] == "base" && options.base.empty ())
                        {
                            options.base = unquote (t[j + 2]);
                        }
                        else if (t[j] == "output" && options.output.empty ())
                        {
                            options.output = unquote (t[j + 2]);
                        }
                    }
                }
            }
        }
        if (tu)
        {
            clang_disposeTranslationUnit (tu);
        }
        clang_disposeIndex (index);
        return options;
    }
}
