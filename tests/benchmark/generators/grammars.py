# Copyright (c) 2026, Heng Yuan
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

"""Writes the SQL lexer of ../sql.hpp, or a lexer for source code or JSON, as a grammar of each generator.

Rule n, from 1, returns the token n, so that every lexer has an action for each rule, and the
comparison sees which rule matched. With distinct actions, each action also has a piece of code of its
own, as if it did some work: compilers turn actions that only return a number into a table lookup.
"""

import pathlib
import re

# C, C++ and Java, with the keywords of C++
SOURCE = """alignas alignof asm auto bool break case catch char class const constexpr const_cast continue
decltype default delete do double dynamic_cast else enum explicit export extern false final float for friend
goto if inline int long mutable namespace new noexcept nullptr operator override private protected public
register reinterpret_cast return short signed sizeof static static_assert static_cast struct switch template
this thread_local throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t
while""".split () + [
    '"//"[^\\n]*',
    '"/*"([^*]|[*]+[^*/])*[*]+"/"',
    r'[\x22]([^\x22\\\n]|[\\][^\n])*[\x22]',
    r'[\x27]([^\x27\\\n]|[\\][^\n])+[\x27]',
    '[a-zA-Z_][a-zA-Z0-9_]*',
    '[0-9]([0-9a-zA-Z_.]|[eE][+-])*',
    r'[ \t\r\n]+'] + ['"%s"' % op for op in (
        '... <<= >>= :: -> ++ -- << >> <= >= == != && || += -= *= /= %= &= |= ^=').split ()] + ['.']

JSON = ['true', 'false', 'null',
        r'[\x22]([^\x22\\\n]|[\\][^\n])*[\x22]',
        '"-"?[0-9]+("."[0-9]+)?([eE][+-]?[0-9]+)?',
        r'[ \t\r\n]+'] + ['"%s"' % ch for ch in '{}[]:,'] + ['.']


def read_rules (sql_hpp):
    """The patterns of sql.hpp, in order."""
    text = sql_hpp.read_text (encoding='utf-8')
    rules = []
    for raw, plain in re.findall (r'cookcc::lex \((?:R"\((.*?)\)"|"(.*?)")\)\]\]', text):
        pattern = raw or plain
        if pattern != '<<EOF>>':
            rules.append (pattern)
    return rules


def quote_names (pattern):
    """The pattern in the syntax that all the other generators share."""
    if re.fullmatch ('[a-z_]+', pattern):
        return '"' + pattern + '"'
    # ' is special outside brackets in CookCC, so sql.hpp has its code
    return re.sub (r"\\x27(?=[^\]]*\[|[^\[\]]*$)", '"\'"', pattern).replace ('\\x27', "'")


def work (n):
    """Code that the compiler cannot merge with that of another rule; see work.hpp."""
    return 'WORK (%d); ' % n


def cookcc (rules, distinct):
    names = ', '.join ('T%d' % n for n in range (1, len (rules) + 1))
    tags = ['    [[cookcc::lex (R"(%s)", token = T%d)]]\n' % (pattern, n)
            for n, pattern in enumerate (rules, 1)]
    if distinct:
        methods = ''.join ('%s    void token%d () { %s}\n' % (tag, n, work (n))
                           for n, tag in enumerate (tags, 1))
    else:
        methods = ''.join (tags) + '    void token () {}\n'
    return """#include "work.hpp"
#include "cookcc_lexer.hpp"

class [[cookcc::option (base = SqlLexer, output = "cookcc_lexer.hpp")]]
Sql : public SqlLexer<Sql>
{
public:
    enum class [[cookcc::tokens]]
    Token { %s };

%s
    [[cookcc::lex ("<<EOF>>", token = $)]]
    void end () {}
};
""" % (names, methods)


def action (n, distinct):
    return '{ %sreturn %d; }' % (work (n) if distinct else '', n)


def lex_rules (rules, distinct):
    return ''.join ('%s\t%s\n' % (quote_names (pattern), action (n, distinct))
                    for n, pattern in enumerate (rules, 1))


def flex (rules, distinct):
    return ('%option noyywrap nounput noinput never-interactive 8bit\n%%\n'
            + lex_rules (rules, distinct) + '%%\n')


def flexcxx (rules, distinct):
    return '%option c++\n' + flex (rules, distinct)


def flexcpp (rules, distinct):
    return ('%class-name = "Scanner"\n%filenames = "flexcpp"\n%lex-source = "flexcpp_lexer.inc"\n'
            '%%\n' + lex_rules (rules, distinct))


def reflex (rules, distinct):
    return '%option lexer=SqlLexer\n%%\n' + lex_rules (rules, distinct) + '%%\n'


def re2c (rules, distinct):
    body = ''.join ('        %s %s\n' % (
        # . is any byte in re2c
        quote_names (pattern) if pattern != '.' else '[^\\n]',
        action (n, distinct))
        for n, pattern in enumerate (rules, 1))
    out = ''
    # a setting also applies to the blocks after it
    for kind, fill in (('Text', 're2c:yyfill:enable = 0;'),
                       ('File', 're2c:yyfill:enable = 1; '
                                're2c:define:YYFILL = "in.fill () == 0";')):
        out += """
static int
lex (%s& in)
{
    in.token = in.cursor;
    /*!re2c
        re2c:eof = 0;
        re2c:api:style = free-form;
        re2c:define:YYCTYPE = "unsigned char";
        re2c:define:YYCURSOR = in.cursor;
        re2c:define:YYMARKER = in.marker;
        re2c:define:YYLIMIT = in.limit;
        %s

        $ { return 0; }
%s    */
}
""" % (kind, fill, body)
    return out


def write_grammars (language, directory, distinct=False):
    rules = {'source': SOURCE, 'json': JSON}.get (language) or read_rules (
        pathlib.Path (__file__).resolve ().parent.parent / 'sql.hpp')
    for name, write in (('cookcc_grammar.hpp', cookcc), ('flex.l', flex), ('flexcxx.l', flexcxx),
                        ('flexcpp.l', flexcpp), ('reflex.l', reflex), ('re2c.re', re2c)):
        (directory / name).write_text (write (rules, distinct), encoding='utf-8')
    return len (rules)
