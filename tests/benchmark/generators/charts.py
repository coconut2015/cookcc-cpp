#!/usr/bin/env python3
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

"""Draws the charts of the user guide from the results of compare.py.

  charts.py [<directory of the results> [<directory for the charts>]]

The default is ../results and docs_src/reference/performance. compare.py --json wrote the results. Those
of wsl-*.json and windows-*.json are of one computer, and those of mac-*.json of another, which get
charts of their own. See ../README.md.
"""

import json
import pathlib
import sys
from html import escape

# the lexers of the page, and the kinds of table that cookcc-cpp and flex both have. flexc++ is left
# out: it takes so long that the bars of the others would be too short to compare
SHOWN = ['cookcc-cpp full', 'cookcc-cpp ecs', 'cookcc-cpp compressed',
         'cookcc-cpp full long_tokens', 'cookcc-cpp ecs long_tokens',
         'cookcc-cpp compressed long_tokens', 'flex -Cf', 'flex -CF', 'flex -Cfe', 'flex -Cem',
         'flex C++ -Cfe', 'RE/flex', 'RE/flex --fast', 're2c']
PAIRS = [('cookcc-cpp full', 'flex -Cf'), ('cookcc-cpp ecs', 'flex -Cfe'),
         ('cookcc-cpp compressed', 'flex -Cem')]

# the lexers of the table with the sizes; long_tokens adds 1 KB at most
SIZES = ['cookcc-cpp full', 'cookcc-cpp ecs', 'cookcc-cpp compressed', 'flex -Cf', 'flex -CF',
         'flex -Cfe', 'flex -Cem', 'flex C++ -Cfe', 'flexc++', 'RE/flex', 'RE/flex --fast', 're2c']
TABLES = ['full', 'ecs', 'compressed']
FILES = [('c', 'C'), ('cpp', 'C++'), ('java', 'Java'), ('json', 'JSON')]
LENGTHS = [4, 6, 8, 12, 16, 24, 32, 64]

INK, SOFT, AXIS = '#191919', '#666666', '#c2c2c2'
OURS, OTHERS, BEHIND = '#257de0', '#b4b4b4', '#ec4647'
WIDTH, NAMES, GAP, ROW, BAR = 760, 170, 16, 24, 14


def load (directory, *names):
    """The compilers of the files, one after the other."""
    return [compiler for name in names
            for compiler in json.loads ((directory / (name + '.json')).read_text (encoding='utf-8'))
            ['compilers']]


def join (first, second):
    """The compilers of two results with the same lexers, each with the texts of both."""
    if [c['compiler'] for c in first] != [c['compiler'] for c in second]:
        sys.exit ('two results that belong together have other compilers')
    joined = []
    for a, b in zip (first, second):
        times = {x['lexer']: x['microseconds'] for x in b['lexers']}
        joined.append ({'compiler': a['compiler'], 'inputs': {**a['inputs'], **b['inputs']},
                        'lexers': [{'lexer': x['lexer'],
                                    'microseconds': {**x['microseconds'], **times[x['lexer']]}}
                                   for x in a['lexers'] if x['lexer'] in times]})
    return joined


def common (compilers, lexers):
    """Those of the lexers that all compilers have, as a lexer can be missing on some computers."""
    found = set.intersection (*({x['lexer'] for x in c['lexers']} for c in compilers))
    return [lexer for lexer in lexers if lexer in found]


def compiler_name (compiler):
    version = compiler['compiler']
    return next (name for word, name in (('Apple', 'Apple clang'), ('clang', 'clang'),
                                         ('Microsoft', 'MSVC'), ('', 'gcc')) if word in version)


def time (compiler, lexer, text):
    """The ms of the fastest run, for text in memory."""
    times = next (x for x in compiler['lexers'] if x['lexer'] == lexer)['microseconds']
    return min (times['memory, ' + text]) / 1000


def size (compiler, lexer):
    """The KB that a lexer adds to the program."""
    return next (x for x in compiler['lexers'] if x['lexer'] == lexer)['bytes'] / 1024


def gain (compiler, a, b, text):
    """How much faster lexer a is than lexer b, in percent."""
    return round (100 * (time (compiler, b, text) / time (compiler, a, text) - 1))


def long_tokens_gain (compiler, table, text):
    """How much faster long_tokens makes a table, in percent."""
    return gain (compiler, 'cookcc-cpp %s long_tokens' % table, 'cookcc-cpp ' + table, text)


def percent (value):
    return '%+d%%' % value if value else '0%'


def text (x, y, words, color=INK, anchor='start', weight='normal'):
    return ('<text x="%.1f" y="%.1f" fill="%s" text-anchor="%s" font-weight="%s">%s</text>\n'
            % (x, y, color, anchor, weight, escape (words)))


def bar (x, y, width, color, hint):
    """A bar from x, to the left if the width is negative, rounded at its end."""
    sign = 1 if width >= 0 else -1
    length = max (abs (width), 1)
    r = min (4, length)
    path = 'M%.1f %.1fh%.1fa%.1f %.1f 0 0 %d %.1f %.1fv%.1fa%.1f %.1f 0 0 %d %.1f %.1fh%.1fz' % (
        x, y, sign * (length - r), r, r, sign > 0, sign * r, r, BAR - 2 * r, r, r, sign > 0,
        -sign * r, r, -sign * (length - r))
    return '<path d="%s" fill="%s"><title>%s</title></path>\n' % (path, color, escape (hint))


def start_of (title, height):
    return ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" role="img" aria-label="%s" '
            'style="width: 100%%; max-width: %dpx; height: auto; margin-bottom: 24px" '
            'font-family="system-ui, -apple-system, \'Segoe UI\', sans-serif" font-size="13">\n'
            % (WIDTH, height, escape (title), WIDTH))


def chart (title, rows, panels, value_text, diverging=False, names=NAMES, own_scale=False,
           only_ours=False):
    """
    One row for each name, with a bar in each panel.

    rows: (name, group or '') of each row; panels: [(title, [value of each row])]; value_text: makes the
    label of a value, or a list with one for each panel; names: the width of the column with the names;
    own_scale: the longest bar of each panel is equally long, for panels that do not compare;
    only_ours: all bars are of cookcc-cpp, and the names are those of its tables
    """
    groups = sum (1 for n, (_, group) in enumerate (rows)
                  if group and (n == 0 or rows[n - 1][1] != group))
    height = 30 + ROW * (len (rows) + groups) + 6
    largest = max (abs (v) for _, values in panels for v in values) or 1
    width = (WIDTH - names - GAP * (len (panels) - 1)) / len (panels)
    if diverging:
        low = max ([0] + [-v for _, values in panels for v in values])
        high = max ([0] + [v for _, values in panels for v in values])
        left = 44 if low else 0
        scale = (width - left - 44) / (low + high or 1)
    else:
        low = left = 0
        scale = (width - 44) / largest
    scales = [(width - 44) / max (values) if own_scale else scale for _, values in panels]
    labels = value_text if isinstance (value_text, list) else [value_text] * len (panels)
    out = [start_of (title, height)]
    starts = [names + n * (width + GAP) + left + low * scale
              for n in range (len (panels))]
    for n, (name, _) in enumerate (panels):
        out.append (text (names + n * (width + GAP), 14, name, SOFT, weight='bold'))
    y = 30
    last = ''
    for n, (name, group) in enumerate (rows):
        if group and group != last:
            out.append (text (0, y + 12, group, INK, weight='bold'))
            y += ROW
            last = group
        ours = name.startswith ('cookcc-cpp')
        out.append (text (12 if group else 0, y + 12, name, weight='bold' if ours else 'normal'))
        for start, scale, label_of, (panel, values) in zip (starts, scales, labels, panels):
            value = values[n]
            color = ((OURS if value >= 0 else BEHIND) if diverging
                     else OURS if ours or only_ours else OTHERS)
            label = label_of (value)
            out.append (bar (start, y, value * scale, color,
                             '%s, %s: %s' % (name, panel, label)))
            end = start + value * scale
            out.append (text (end + 6, y + 12, label) if value >= 0 else
                        text (end - 6, y + 12, label, anchor='end'))
        y += ROW
    for start in starts:
        out.append ('<path d="M%.1f 24V%.1f" stroke="%s" stroke-width="1"/>\n' % (start, y, AXIS))
    return ''.join (out) + '</svg>\n'


def range_chart (title, rows, panels, names):
    """
    One row for each name, with a bar from the smallest to the largest percentage in each panel.

    rows: the names; panels: [(title, [(smallest, largest) of each row])]
    """
    height = 30 + ROW * len (rows) + 6
    width = (WIDTH - names - GAP * (len (panels) - 1)) / len (panels)
    low = max ([0] + [-v for _, values in panels for v, _ in values])
    high = max ([0] + [v for _, values in panels for _, v in values])
    scale = (width - 104) / (low + high or 1)
    starts = [names + n * (width + GAP) + low * scale for n in range (len (panels))]
    out = [start_of (title, height)]
    for n, (name, _) in enumerate (panels):
        out.append (text (names + n * (width + GAP), 14, name, SOFT, weight='bold'))
    for n, name in enumerate (rows):
        y = 30 + ROW * n
        out.append (text (0, y + 12, name))
        for start, (panel, values) in zip (starts, panels):
            first, last = values[n]
            label = percent (first) if first == last else '%s to %s' % (percent (first), percent (last))
            for a, b, color in ((first, min (last, 0), BEHIND), (max (first, 0), last, OURS)):
                if a < b or first == last == a:
                    # wide enough to see, on its side of the line at 0
                    length = max ((b - a) * scale, 3)
                    left = start + (b * scale - length if color == BEHIND else a * scale)
                    out.append ('<rect x="%.1f" y="%.1f" width="%.1f" height="%d" fill="%s">'
                                '<title>%s</title></rect>\n'
                                % (left, y, length, BAR, color,
                                   escape ('%s, %s: %s' % (name, panel, label))))
            out.append (text (start + max (last, 0) * scale + 6, y + 12, label))
    for start in starts:
        out.append ('<path d="M%.1f 24V%.1f" stroke="%s" stroke-width="1"/>\n'
                    % (start, 30 + ROW * len (rows), AXIS))
    return ''.join (out) + '</svg>\n'


def save (path, svg):
    path.parent.mkdir (parents=True, exist_ok=True)
    path.write_bytes (svg.encode ('utf-8'))


def draw_speed (target, distinct, plain, files):
    """
    The charts of one computer that compare the lexers.

    distinct, plain: the results with and without --distinct-actions; files: those of the real files
    """
    if [c['compiler'] for c in distinct] != [c['compiler'] for c in plain]:
        sys.exit ('the results with and without --distinct-actions have other compilers')
    shown = common (distinct + plain, SHOWN)
    pairs = [pair for pair in PAIRS if len (common (distinct + plain, pair)) == 2]
    inputs = [('text', 'Ordinary text', distinct, 'corpus'),
              ('return-only', 'Ordinary text, actions that only return a token', plain, 'corpus'),
              ('long', 'Long tokens', distinct, 'long')]
    for name, title, results, label in inputs:
        order = sorted (shown, key=lambda lexer: time (results[0], lexer, label))
        save (target / (name + '.svg'),
              chart (title + ': the time of each lexer in ms', [(lexer, '') for lexer in order],
                     [(compiler_name (c) + ', ms', [time (c, lexer, label) for lexer in order])
                      for c in results], lambda v: '%.1f' % v, names=265))

    rows = [('%s / %s' % (a.split ()[1], b.split ()[1]), title.replace (
                 ', actions that only return a token', ', return only'), results, label, a, b)
            for _, title, results, label in inputs for a, b in pairs]
    save (target / 'flex-gap.svg',
          chart ('How much faster or slower cookcc-cpp is than flex with the same kind of table',
                 [row[:2] for row in rows],
                 [(compiler_name (distinct[n]),
                   [gain (results[n], a, b, label) for _, _, results, label, a, b in rows])
                  for n in range (len (distinct))], percent, diverging=True))

    # the files differ in size, so their times do not compare
    order = sorted (common (files[:1], SHOWN), key=lambda lexer: time (files[0], lexer, 'c'))
    save (target / 'real-files.svg',
          chart ('Real files: the time of each lexer in ms, with ' + compiler_name (files[0]),
                 [(lexer, '') for lexer in order],
                 [(name + ', ms', [time (files[0], lexer, label) for lexer in order])
                  for label, name in FILES], lambda v: '%.1f' % v, names=265, own_scale=True))


def draw_long_tokens (target, distinct, files, mac_files, lengths):
    """The charts of the option long_tokens. distinct has the compilers of both computers."""
    for name, results, where in (('real-files', files, 'the Intel computer'),
                                 ('mac-real-files', mac_files, 'the Mac')):
        rows = [(table, group, label) for label, group in FILES for table in TABLES]
        save (target / (name + '.svg'),
              chart ('Real files: how much faster or slower long_tokens is on ' + where,
                     [row[:2] for row in rows],
                     [(compiler_name (c), [long_tokens_gain (c, table, label)
                                           for table, _, label in rows]) for c in results],
                     percent, diverging=True, names=110))

    rows = [(table, '') for table in TABLES]
    save (target / 'long.svg',
          chart ('Long tokens: how many times as fast long_tokens is', rows,
                 [(compiler_name (c), [time (c, 'cookcc-cpp ' + table, 'long')
                                       / time (c, 'cookcc-cpp %s long_tokens' % table, 'long')
                                       for table in TABLES]) for c in distinct],
                 lambda v: '%.1f\u00d7' % v, names=110, only_ours=True))
    save (target / 'text.svg',
          chart ('Ordinary text: how much faster or slower long_tokens is', rows,
                 [(compiler_name (c), [long_tokens_gain (c, table, 'corpus') for table in TABLES])
                  for c in distinct], percent, diverging=True, names=110))

    def span (table, length):
        gains = [long_tokens_gain (c, table, '%s-%d' % (kind, length))
                 for c in lengths for kind in ('name', 'string')]
        return min (gains), max (gains)

    save (target / 'lengths.svg',
          range_chart ('How much faster or slower long_tokens is for tokens of each length',
                       ['%d chars' % length for length in LENGTHS],
                       [(table, [span (table, length) for length in LENGTHS]) for table in TABLES],
                       names=80))


def main ():
    here = pathlib.Path (__file__).resolve ().parent
    if len (sys.argv) > 3 or any (arg.startswith ('-') for arg in sys.argv[1:]):
        sys.exit (__doc__)
    results = pathlib.Path (sys.argv[1]) if len (sys.argv) > 1 else here.parent / 'results'
    target = (pathlib.Path (sys.argv[2]) if len (sys.argv) > 2
              else here.parents[2] / 'docs_src' / 'reference' / 'performance')

    distinct = load (results, 'wsl-distinct', 'windows-distinct')
    files = join (load (results, 'wsl-source', 'windows-source'),
                  load (results, 'wsl-json', 'windows-json'))
    mac_distinct = load (results, 'mac-distinct')
    mac_files = join (load (results, 'mac-source'), load (results, 'mac-json'))
    draw_speed (target, distinct, load (results, 'wsl-plain', 'windows-plain'), files)
    draw_speed (target / 'mac', mac_distinct, load (results, 'mac-plain'), mac_files)

    order = sorted (common (distinct, SIZES), key=lambda lexer: size (distinct[0], lexer))
    save (target / 'size.svg',
          chart ('What each lexer adds to the program in KB', [(lexer, '') for lexer in order],
                 [(compiler_name (c) + ', KB', [size (c, lexer) for lexer in order])
                  for c in distinct], lambda v: '%.0f' % v))
    save (target / 'table-formats.svg',
          chart ('The time in ms and the size in KB of each table format',
                 [(table, '') for table in reversed (TABLES)],
                 [(name + ', ms', [time (distinct[0], 'cookcc-cpp ' + table, label)
                                   for table in reversed (TABLES)])
                  for name, label in (('Source code and prose', 'corpus'), ('SQL', 'short'))]
                 + [('Code and tables, KB', [size (distinct[0], 'cookcc-cpp ' + table)
                                             for table in reversed (TABLES)])],
                 [lambda v: '%.1f' % v] * 2 + [lambda v: '%.0f' % v], names=110, own_scale=True,
                 only_ours=True))
    draw_long_tokens (target / 'long-tokens', distinct + mac_distinct, files, mac_files,
                      load (results, 'wsl-lengths', 'windows-lengths'))


main ()
