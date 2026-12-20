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

"""Draws the charts of the performance page from the results of compare.py.

  charts.py <directory for the charts> <distinct> <plain> [<distinct> <plain>...]

<distinct> is what compare.py --json wrote for --distinct-actions, and <plain> what it wrote without
it. Each pair adds its compilers to all charts, so give only results of one computer together. See
../README.md.
"""

import json
import pathlib
import sys
from html import escape

# the lexers of the page, and the kinds of table that cookcc-cpp and flex both have
SHOWN = ['cookcc-cpp full', 'cookcc-cpp ecs', 'cookcc-cpp compressed', 'flex -Cf', 'flex -CF',
         'flex -Cfe', 'flex -Cem', 'flex C++ -Cfe', 'flexc++', 'RE/flex', 'RE/flex --fast', 're2c']
PAIRS = [('cookcc-cpp full', 'flex -Cf'), ('cookcc-cpp ecs', 'flex -Cfe'),
         ('cookcc-cpp compressed', 'flex -Cem')]
COST = ['cookcc-cpp full', 'cookcc-cpp ecs', 'cookcc-cpp compressed', 'flex -Cf', 'flex -Cfe',
        'flex -Cem', 'RE/flex --fast', 're2c']

INK, SOFT, AXIS = '#191919', '#666666', '#c2c2c2'
OURS, OTHERS, BEHIND = '#257de0', '#b4b4b4', '#ec4647'
WIDTH, NAMES, GAP, ROW, BAR = 760, 170, 16, 24, 14


def compiler_name (compiler):
    version = compiler['compiler']
    return next (name for word, name in (('Apple', 'Apple clang'), ('clang', 'clang'),
                                         ('Microsoft', 'MSVC'), ('', 'gcc')) if word in version)


def speed (compiler, lexer, text):
    """MB/s of the fastest run, in memory if the lexer can read that."""
    times = next (x for x in compiler['lexers'] if x['lexer'] == lexer)['microseconds']
    runs = times.get ('memory, ' + text) or times['file, ' + text]
    return compiler['inputs'][text]['bytes'] / min (runs)


def cost (compiler, lexer):
    """The ns for a token and for a byte that explain the times of SQL with short and long tokens."""
    (bytes1, tokens1), (bytes2, tokens2) = [
        (compiler['inputs'][text]['bytes'], compiler['inputs'][text]['tokens'])
        for text in ('short', 'long')]
    time1 = bytes1 / speed (compiler, lexer, 'short') * 1000
    time2 = bytes2 / speed (compiler, lexer, 'long') * 1000
    ratio = bytes1 / bytes2
    token = (time1 - time2 * ratio) / (tokens1 - tokens2 * ratio)
    return token, (time1 - token * tokens1) / bytes1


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


def chart (title, rows, panels, value_text, diverging=False):
    """
    One row for each name, with a bar in each panel.

    rows: (name, group or '') of each row; panels: [(title, [value of each row])]
    """
    groups = sum (1 for n, (_, group) in enumerate (rows)
                  if group and (n == 0 or rows[n - 1][1] != group))
    height = 30 + ROW * (len (rows) + groups) + 6
    largest = max (abs (v) for _, values in panels for v in values) or 1
    width = (WIDTH - NAMES - GAP * (len (panels) - 1)) / len (panels)
    if diverging:
        low = max ([0] + [-v for _, values in panels for v in values])
        high = max ([0] + [v for _, values in panels for v in values])
        left = 44 if low else 0
        scale = (width - left - 44) / (low + high or 1)
    else:
        low = left = 0
        scale = (width - 44) / largest
    out = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" role="img" aria-label="%s" '
           'style="width: 100%%; max-width: %dpx; height: auto; margin-bottom: 24px" '
           'font-family="system-ui, -apple-system, \'Segoe UI\', sans-serif" font-size="13">\n'
           % (WIDTH, height, escape (title), WIDTH)]
    starts = [NAMES + n * (width + GAP) + left + low * scale
              for n in range (len (panels))]
    for n, (name, _) in enumerate (panels):
        out.append (text (NAMES + n * (width + GAP), 14, name, SOFT, weight='bold'))
    y = 30
    last = ''
    for n, (name, group) in enumerate (rows):
        if group and group != last:
            out.append (text (0, y + 12, group, INK, weight='bold'))
            y += ROW
            last = group
        ours = name.startswith ('cookcc-cpp')
        out.append (text (12 if group else 0, y + 12, name, weight='bold' if ours else 'normal'))
        for start, (panel, values) in zip (starts, panels):
            value = values[n]
            color = (OURS if value >= 0 else BEHIND) if diverging else OURS if ours else OTHERS
            label = value_text (value)
            out.append (bar (start, y, value * scale, color,
                             '%s, %s: %s' % (name, panel, label)))
            end = start + value * scale
            out.append (text (end + 6, y + 12, label) if value >= 0 else
                        text (end - 6, y + 12, label, anchor='end'))
        y += ROW
    for start in starts:
        out.append ('<path d="M%.1f 24V%.1f" stroke="%s" stroke-width="1"/>\n' % (start, y, AXIS))
    return ''.join (out) + '</svg>\n'


def main ():
    if len (sys.argv) < 4 or len (sys.argv) % 2:
        sys.exit (__doc__)
    target = pathlib.Path (sys.argv[1])
    target.mkdir (parents=True, exist_ok=True)
    distinct, plain = [
        [compiler for path in sys.argv[first::2]
         for compiler in json.loads (pathlib.Path (path).read_text (encoding='utf-8'))['compilers']]
        for first in (2, 3)]
    if [c['compiler'] for c in distinct] != [c['compiler'] for c in plain]:
        sys.exit ('the results with and without --distinct-actions have other compilers')
    # a lexer can be missing on some computers
    found = set.intersection (*({x['lexer'] for x in c['lexers']} for c in distinct + plain))
    shown, compared = [[lexer for lexer in names if lexer in found] for names in (SHOWN, COST)]
    pairs = [pair for pair in PAIRS if found.issuperset (pair)]

    def save (name, *args, **options):
        (target / (name + '.svg')).write_text (chart (*args, **options), encoding='utf-8',
                                               newline='\n')

    inputs = [('text', 'Ordinary text', distinct, 'corpus'),
              ('return-only', 'Ordinary text, actions that only return a token', plain, 'corpus'),
              ('long', 'Long tokens', distinct, 'long')]
    for name, title, results, label in inputs:
        order = sorted (shown, key=lambda lexer: -speed (results[0], lexer, label))
        save (name, title + ': the speed of each lexer in MB/s', [(lexer, '') for lexer in order],
              [(compiler_name (c) + ', MB/s', [speed (c, lexer, label) for lexer in order])
               for c in results], lambda v: '%.0f' % v)

    rows = [('%s / %s' % (a.split ()[1], b.split ()[1]), title.replace (
                 ', actions that only return a token', ', return only'), results, label, a, b)
            for _, title, results, label in inputs for a, b in pairs]
    save ('flex-gap', 'How much faster or slower cookcc-cpp is than flex with the same kind of table',
          [row[:2] for row in rows],
          [(compiler_name (distinct[n]),
            [round (100 * (speed (results[n], a, label) / speed (results[n], b, label) - 1))
             for _, _, results, label, a, b in rows]) for n in range (len (distinct))],
          lambda v: '%+d%%' % v if v else '0%', diverging=True)

    for index, name, title in ((0, 'token-cost', 'ns for each token'),
                               (1, 'byte-cost', 'ns for each byte')):
        order = sorted (compared, key=lambda lexer: cost (distinct[0], lexer)[index])
        save (name, title, [(lexer, '') for lexer in order],
              [(compiler_name (c) + ', ' + title, [cost (c, lexer)[index] for lexer in order])
               for c in distinct], lambda v: '%.1f' % v)


main ()
