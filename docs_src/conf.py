# Sphinx configuration for the cookcc-cpp documentation, set up like CookCC's.
#
# Build from the repository root with
#   sphinx-build -W --keep-going -b html docs_src build/docs
#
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

import pathlib
import re

from pygments.lexer import bygroups, include, inherit
from pygments.lexers.c_cpp import CppLexer
from pygments.token import Name, Punctuation, String

project = 'cookcc-cpp'
copyright = '2026, Heng Yuan'
author = 'Heng Yuan'

# the version in CMakeLists.txt
_cmake = pathlib.Path(__file__).parent.parent / 'CMakeLists.txt'
version = re.search(r'project \(cookcc-cpp VERSION ([0-9.]+)',
                    _cmake.read_text(encoding='utf-8')).group(1)
release = version

extensions = ['sphinx.ext.extlinks', 'sphinx.ext.githubpages']
source_suffix = {'.rst': 'restructuredtext'}
root_doc = 'index'
language = 'en'
exclude_patterns = ['_build', 'Thumbs.db', '.DS_Store']
highlight_language = 'cpp'

# :cookcc:`title <lexer/patterns>` is a page of CookCC's documentation; /dev/ is
# the version with the features that cookcc-cpp needs.
extlinks = {
    'cookcc': ('https://coconut2015.github.io/cookcc/dev/%s.html', None),
    'source': ('https://github.com/coconut2015/cookcc-cpp/blob/master/%s', None),
}

html_theme = 'sphinx_rtd_theme'
html_title = 'cookcc-cpp %s documentation' % release
html_static_path = ['_static']
html_css_files = ['theme_overrides.css']
html_theme_options = {
    'navigation_depth': 3,
    'collapse_navigation': False,
}
html_context = {
    'display_github': True,
    'github_user': 'coconut2015',
    'github_repo': 'cookcc-cpp',
    'github_version': 'master',
    'conf_py_path': '/docs_src/',
}
html_show_sourcelink = False
html_copy_source = False


class CookccLexer(CppLexer):
    """C++ with [[cookcc::...]] tags, whose arguments Pygments does not read."""

    _tag = (r'(\[\[)(cookcc::\w+)', bygroups(Punctuation, Name.Decorator), 'cookcc')

    tokens = {
        'statements': [_tag, inherit],
        'classname': [_tag, inherit],
        'enumname': [_tag, inherit],
        'cookcc': [
            (r'\]\]', Punctuation, '#pop'),
            (r'(R")([^\\()\s]{,16})\([\s\S]*?\)\2"', String),
            (r'"(\\.|[^"\\])*"', String),
            (r'\$', Name.Constant),
            include('whitespace'),
            include('statements'),
        ],
    }


def setup(app):
    app.add_lexer('cpp', CookccLexer)
