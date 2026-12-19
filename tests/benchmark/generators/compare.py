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

"""Compares the speed of cookcc-cpp's lexers with those of other generators.

  compare.py --tool <cookcc-cpp> --jar <cookcc.jar> [options] <text file>...

A generator that is not found is left out, with a note. See ../README.md.
"""

import argparse
import os
import pathlib
import random
import shutil
import statistics
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

from grammars import write_grammars

HERE = pathlib.Path (__file__).resolve ().parent

SHORT_WORDS = ['select', 'from', 'where', 'customer_name', 'orders', 'id', '=', '<>',
               "'it''s ok'", '12345', '3.14e10', '-- a comment here\n', '\n', '  ', 'group', 'by',
               'x1', '(', ')', ',']
LONG_WORDS = ['-- this is a rather long comment line that goes on and on for quite a while to '
              'stress the inner loop\n',
              'a_very_long_identifier_name_for_testing_purposes_only_xxxxxxxxxxxxxxxx',
              "'a long string literal with many characters inside it and ''escaped'' quotes'",
              ' ' * 40]


def parse_args ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    add = parser.add_argument
    add ('--tool', required=True, help='the cookcc-cpp to measure')
    add ('--jar', default=os.environ.get ('COOKCC_JAR'), help='the CookCC jar ($COOKCC_JAR)')
    add ('--cxx', default='clang++,g++', help='the compilers, separated by commas')
    add ('--flex', default='flex')
    add ('--flex-include', default='/usr/include', help='where FlexLexer.h is')
    add ('--flexcpp', default='flexc++')
    add ('--flexcpp-skeletons', default='/usr/share/flexc++')
    add ('--re2c', default='re2c')
    add ('--reflex', default='reflex')
    add ('--reflex-include', default='/usr/include')
    add ('--reflex-lib', default='libreflex.a',
         help='the static library; {cxx} in it is the name of the compiler')
    add ('--runs', type=int, default=7, help='how often each program runs')
    add ('--passes', type=int, default=2, help='passes over the input in each run')
    add ('--size', type=int, default=32, help='MB of the generated inputs')
    add ('--distinct-actions', action='store_true',
         help='give each action code of its own, instead of only returning the token')
    add ('--only', help='only lexers whose name contains this')
    add ('inputs', nargs='*', help='text files')
    args = parser.parse_args ()
    if not args.jar:
        parser.error ('--jar or COOKCC_JAR is needed')
    return args


def run (command, **options):
    done = subprocess.run ([str (c) for c in command], capture_output=True, text=True, **options)
    if done.returncode:
        sys.exit ('%s\n%s%s' % (' '.join (map (str, command)), done.stdout, done.stderr))
    return done.stdout


def lexers (args):
    """Name, generator, source file, command line after the generator, extra compiler flags."""
    found = []
    for table in ('full', 'ecs', 'compressed'):
        found.append (('cookcc-cpp ' + table, args.tool, 'cookcc',
                       ['--keep-grammar', '--cookcc-jar', os.path.abspath (args.jar),
                        '--lexer-table', table, '-o', 'cookcc_lexer.hpp', 'cookcc_grammar.hpp'], []))
    for options in ('-Cf', '-CF', '-Cfe', '-Ce', '-Cem'):
        found.append (('flex ' + options, args.flex, 'flex',
                       [options, '-o', 'flex_lexer.inc', 'flex.l'], []))
    # -CF does not work with the C++ class
    for options in ('-Cf', '-Cfe', '-Cem'):
        found.append (('flex C++ ' + options, args.flex, 'flexcxx',
                       [options, '-o', 'flexcxx_lexer.inc', 'flexcxx.l'],
                       ['-I' + args.flex_include]))
    found.append (('flexc++', args.flexcpp, 'flexcpp',
                   ['-S', args.flexcpp_skeletons, 'flexcpp.l'], []))
    # RE/flex writes the tables only to a file with a name such as .cpp
    for options in ([], ['--full'], ['--fast']):
        found.append ((' '.join (['RE/flex'] + options), args.reflex, 'reflex',
                       options + ['-o', 'reflex_lexer.cpp', 'reflex.l'],
                       ['-I' + args.reflex_include, args.reflex_lib]))
    found.append (('re2c', args.re2c, 're2c', ['-o', 're2c_lexer.inc', 're2c.re'], []))
    result = []
    for lexer in found:
        if args.only and args.only not in lexer[0]:
            continue
        if not shutil.which (lexer[1]):
            print ('not found, left out: ' + lexer[0], file=sys.stderr)
            continue
        result.append (lexer)
    return result


def build (number, lexer, compilers, work, distinct):
    """Generates and compiles a lexer. Returns {compiler: program}."""
    name, generator, source, options, flags = lexer
    directory = work / str (number)
    directory.mkdir ()
    write_grammars (HERE.parent / 'sql.hpp', directory, distinct)
    if generator:
        run ([os.path.abspath (shutil.which (generator))] + options, cwd=directory)
    programs = {}
    for cxx in compilers:
        base = os.path.basename (cxx)
        programs[cxx] = directory / base
        run ([cxx, '-std=c++17', '-O2', '-w', '-I' + str (directory), '-I' + str (HERE),
              HERE / 'main.cpp', HERE / (source + '.cpp'), '-o', programs[cxx]]
             + [flag.replace ('{cxx}', base) for flag in flags])
    return programs


def size_of (program):
    """Bytes of code and data."""
    fields = run (['size', program]).splitlines ()[1].split ()
    return int (fields[0]) + int (fields[1])


def make_inputs (args, work):
    inputs = []
    for name, words in (('short', SHORT_WORDS), ('long', LONG_WORDS)):
        choice = random.Random (42)
        parts = []
        size = 0
        while size < args.size * 1024 * 1024:
            parts.append (choice.choice (words) + ' ')
            size += len (parts[-1])
        path = work / (name + '.txt')
        path.write_text (''.join (parts), encoding='ascii', newline='\n')
        inputs.append ((name, path))
    return inputs + [(pathlib.Path (path).stem, pathlib.Path (path)) for path in args.inputs]


def main ():
    args = parse_args ()
    compilers = args.cxx.split (',')
    with tempfile.TemporaryDirectory () as name:
        work = pathlib.Path (name)
        all_lexers = lexers (args)
        none = build ('none', ('', '', 'none', [], []), compilers, work, False)
        with ThreadPoolExecutor (max (1, (os.cpu_count () or 2) // 4)) as pool:
            programs = list (pool.map (lambda n: build (n, all_lexers[n], compilers, work,
                                                         args.distinct_actions),
                                       range (len (all_lexers))))
        inputs = make_inputs (args, work)
        for cxx in compilers:
            measure (args, cxx, all_lexers, programs, inputs, size_of (none[cxx]))


def measure (args, cxx, all_lexers, programs, inputs, empty):
    columns = [(mode, label, path) for mode in ('memory', 'file') for label, path in inputs]
    times = {}
    tokens = {}
    order = list (range (len (all_lexers)))
    for count in range (args.runs):
        # another order each time, so that a slow moment does not always hit the same lexer
        random.Random (count).shuffle (order)
        for mode, label, path in columns:
            for n in order:
                out = run ([programs[n][cxx], mode, path, args.passes]).split ()
                if out == ['none']:
                    continue
                times.setdefault ((n, mode, label), []).append (int (out[0]))
                expected = tokens.setdefault (label, out[1:])
                if expected != out[1:]:
                    sys.exit ('MISMATCH: %s found other tokens in %s (%s)'
                              % (all_lexers[n][0], label, mode))

    version = run ([cxx, '--version']).splitlines ()[0]
    print ('\n## %s\n\nMB/s\n' % version)
    print ('| Lexer | ' + ' | '.join ('%s, %s' % (mode, label) for mode, label, _ in columns)
           + ' | KB |')
    print ('|---' * (len (columns) + 2) + '|')
    noise = []
    for n, lexer in enumerate (all_lexers):
        cells = []
        for mode, label, path in columns:
            runs = times.get ((n, mode, label))
            if not runs:
                cells.append ('')
                continue
            # bytes in a microsecond are MB in a second
            cells.append ('%.0f' % (path.stat ().st_size / min (runs)))
            noise.append (statistics.median (runs) / min (runs) - 1)
        print ('| %s | %s | %.0f |' % (lexer[0], ' | '.join (cells),
                                       (size_of (programs[n][cxx]) - empty) / 1024))
    print ('\nThe median run was %.1f%% slower than the fastest on average, %.1f%% at most.'
           % (100 * statistics.mean (noise), 100 * max (noise)))
    for label, path in inputs:
        print ('%s: %.1f MB, %s tokens' % (label, path.stat ().st_size / 1e6, tokens[label][0]))


main ()
