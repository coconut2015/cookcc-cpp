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

A generator that is not found is left out, with a note. With --generate, it only writes the lexers
to a directory. --generated compiles and measures those, also on Windows with --cxx cl. See
../README.md.
"""

import argparse
import json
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
    add ('--tool', help='the cookcc-cpp to measure')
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
    add ('--language', choices=['sql', 'source', 'json'],
         help='what the lexers read: SQL (the default), also from generated inputs, or only text '
              'files with C, C++ or Java source, or with JSON')
    add ('--only', help='only lexers whose name contains this')
    add ('--generate', metavar='DIR', help='only write the lexers to this new directory')
    add ('--generated', metavar='DIR', help='use the lexers that --generate wrote')
    add ('--json', help='also write every run to this file, for charts.py')
    add ('inputs', nargs='*', help='text files')
    args = parser.parse_args ()
    if not args.generated and not (args.tool and args.jar):
        parser.error ('--tool, and --jar or COOKCC_JAR, are needed')
    if args.generated:
        if args.generate or args.distinct_actions or args.language:
            parser.error ('--generate, --distinct-actions and --language do not go with --generated')
        settings = pathlib.Path (args.generated) / 'settings.json'
        vars (args).update (json.loads (settings.read_text ()))
    args.language = args.language or 'sql'
    if args.language != 'sql' and not (args.inputs or args.generate):
        parser.error ('the lexers for %s need text files' % args.language)
    return args


def run (command, **options):
    done = subprocess.run ([str (c) for c in command], capture_output=True, text=True, **options)
    if done.returncode:
        sys.exit ('%s\n%s%s' % (' '.join (map (str, command)), done.stdout, done.stderr))
    return done.stdout


def lexers (args):
    """
    Name, generator, source file, command line after the generator, extra compiler flags, and a
    directory. The names of flex -Cf and flex -CF are the same directory on Windows.
    """
    found = []
    for name, options in (('', ['--no-long-tokens']), (' long_tokens', ['--long-tokens'])):
        for table in ('full', 'ecs', 'compressed'):
            found.append (('cookcc-cpp ' + table + name, args.tool, 'cookcc',
                           ['--keep-grammar', '--cookcc-jar', os.path.abspath (args.jar or ''),
                            '--lexer-table', table] + options
                           + ['cookcc_grammar.hpp', '-I' + str (HERE)], []))
    for options in ('-Cf', '-CF', '-Cfe', '-Ce', '-Cem'):
        found.append (('flex ' + options, args.flex, 'flex',
                       [options, '-o', 'flex_lexer.inc', 'flex.l'], []))
    # -CF does not work with the C++ class
    for options in ('-Cf', '-Cfe', '-Cem'):
        found.append (('flex C++ ' + options, args.flex, 'flexcxx',
                       [options, '-o', 'flexcxx_lexer.inc', 'flexcxx.l'],
                       []))
    found.append (('flexc++', args.flexcpp, 'flexcpp',
                   ['-S', args.flexcpp_skeletons, 'flexcpp.l'], []))
    # RE/flex writes the tables only to a file with a name such as .cpp
    for options in ([], ['--full'], ['--fast']):
        found.append ((' '.join (['RE/flex'] + options), args.reflex, 'reflex',
                       options + ['-o', 'reflex_lexer.cpp', 'reflex.l'],
                       ['-I' + os.path.abspath (args.reflex_include),
                        os.path.abspath (args.reflex_lib)]))
    found.append (('re2c', args.re2c, 're2c', ['-o', 're2c_lexer.inc', 're2c.re'], []))
    result = []
    for number, lexer in enumerate (found, 1):
        lexer += ('%02d-%s' % (number, lexer[2]),)
        if args.only and args.only not in lexer[0]:
            continue
        if args.generated:
            if (pathlib.Path (args.generated) / lexer[5]).is_dir ():
                result.append (lexer)
            continue
        if not shutil.which (lexer[1]):
            print ('not found, left out: ' + lexer[0], file=sys.stderr)
            continue
        result.append (lexer)
    return result


def generate (lexer, work, args):
    """Writes the source files of a lexer to a directory of its own."""
    name, generator, source, options, flags, directory = lexer
    directory = work / directory
    directory.mkdir (parents=True)
    write_grammars (args.language, directory, args.distinct_actions)
    if source == 'flexcxx':
        shutil.copy (pathlib.Path (args.flex_include) / 'FlexLexer.h', directory)
    if generator:
        run ([os.path.abspath (shutil.which (generator))] + options, cwd=directory)


def build (lexer, compilers, sources, work):
    """Compiles a lexer. Returns {compiler: program}."""
    name, generator, source, options, flags, directory = lexer
    sources = sources / directory
    directory = work / ('build-' + directory)
    directory.mkdir ()
    programs = {}
    for number, cxx in enumerate (compilers):
        base = os.path.basename (cxx)
        programs[cxx] = directory / ('%d-%s.exe' % (number, base))
        files = [HERE / 'main.cpp', HERE / (source + '.cpp')]
        includes = ['-I' + str (sources), '-I' + str (HERE)]
        cxx_flags = [flag.replace ('{cxx}', base) for flag in flags]
        if is_msvc (cxx):
            # flex needs unistd.h only for interactive lexers
            run ([cxx, '/nologo', '/std:c++17', '/permissive-', '/O2', '/EHsc', '/w', '/DNOMINMAX',
                  '/DYY_NO_UNISTD_H', '/FI', 'work.hpp'] + includes + files
                 + ['/Fe:' + str (programs[cxx])] + cxx_flags, cwd=directory)
        else:
            run ([cxx, '-std=c++17', '-O2', '-w', '-include', 'work.hpp'] + includes + files
                 + ['-o', programs[cxx]] + cxx_flags)
    return programs


def is_msvc (cxx):
    return os.path.basename (cxx).lower () in ('cl', 'cl.exe')


def version_of (cxx):
    if is_msvc (cxx):
        return subprocess.run ([cxx], capture_output=True, text=True).stderr.splitlines ()[0]
    return run ([cxx, '--version']).splitlines ()[0]


def size_of (program):
    """Bytes of code and data."""
    if os.name == 'nt':
        return os.path.getsize (program)
    if sys.platform == 'darwin':
        # the totals are whole pages, so add up the sections, such as "  Section __text: 1234",
        # without those that are only zeros
        return sum (int (line.split (':')[1].split ()[0])
                    for line in run (['size', '-m', program]).splitlines ()
                    if line.strip ().startswith ('Section ')
                    and '__bss' not in line and '__common' not in line)
    fields = run (['size', program]).splitlines ()[1].split ()
    return int (fields[0]) + int (fields[1])


def make_inputs (args, work):
    inputs = []
    for name, words in () if args.language != 'sql' else (('short', SHORT_WORDS), ('long', LONG_WORDS)):
        choice = random.Random (42)
        parts = []
        size = 0
        while size < args.size * 1024 * 1024:
            parts.append (choice.choice (words) + ' ')
            size += len (parts[-1])
        path = work / (name + '.txt')
        path.write_bytes (''.join (parts).encode ('ascii'))
        inputs.append ((name, path))
    return inputs + [(pathlib.Path (path).stem, pathlib.Path (path)) for path in args.inputs]


def main ():
    args = parse_args ()
    compilers = args.cxx.split (',')
    with tempfile.TemporaryDirectory () as name:
        work = pathlib.Path (name)
        all_lexers = lexers (args)
        if not all_lexers:
            sys.exit ('no lexers')
        sources = pathlib.Path (args.generate or args.generated or work / 'sources').resolve ()
        if args.generate and sources.exists ():
            sys.exit ('%s exists' % sources)
        with ThreadPoolExecutor (max (1, (os.cpu_count () or 2) // 4)) as pool:
            if not args.generated:
                list (pool.map (lambda lexer: generate (lexer, sources, args), all_lexers))
                (sources / 'settings.json').write_text (json.dumps (
                    {'distinct_actions': args.distinct_actions, 'language': args.language}))
            if args.generate:
                return
            none = build (('none', '', 'none', [], [], '00-none'), compilers, sources, work)
            programs = list (pool.map (lambda lexer: build (lexer, compilers, sources, work),
                                       all_lexers))
        inputs = make_inputs (args, work)
        results = [measure (args, cxx, all_lexers, programs, inputs, size_of (none[cxx]))
                   for cxx in compilers]
    if args.json:
        with open (args.json, 'w', encoding='utf-8', newline='\n') as out:
            json.dump ({'distinct_actions': args.distinct_actions, 'compilers': results}, out)
            out.write ('\n')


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

    version = version_of (cxx)
    print ('\n## %s\n\nMB/s\n' % version)
    print ('| Lexer | ' + ' | '.join ('%s, %s' % (mode, label) for mode, label, _ in columns)
           + ' | KB |')
    print ('|---' * (len (columns) + 2) + '|')
    noise = []
    saved = []
    for n, lexer in enumerate (all_lexers):
        cells = []
        size = size_of (programs[n][cxx]) - empty
        saved.append ({'lexer': lexer[0], 'bytes': size, 'microseconds': {}})
        for mode, label, path in columns:
            runs = times.get ((n, mode, label))
            if not runs:
                cells.append ('')
                continue
            saved[-1]['microseconds'][mode + ', ' + label] = runs
            # bytes in a microsecond are MB in a second
            cells.append ('%.0f' % (path.stat ().st_size / min (runs)))
            noise.append (statistics.median (runs) / min (runs) - 1)
        print ('| %s | %s | %.0f |' % (lexer[0], ' | '.join (cells), size / 1024))
    print ('\nThe median run was %.1f%% slower than the fastest on average, %.1f%% at most.'
           % (100 * statistics.mean (noise), 100 * max (noise)))
    for label, path in inputs:
        print ('%s: %.1f MB, %s tokens' % (label, path.stat ().st_size / 1e6, tokens[label][0]))
    return {'compiler': version,
            'inputs': {label: {'bytes': path.stat ().st_size, 'tokens': int (tokens[label][0])}
                       for label, path in inputs},
            'lexers': saved}


main ()
