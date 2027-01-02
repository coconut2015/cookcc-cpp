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
// Runs a parser test grammar over the file given, as the main () of CookCC's generated Java
// parsers does. GRAMMAR_HEADER and GRAMMAR_CLASS name the grammar. A grammar that defines
// GRAMMAR_HAS_MAIN runs its own static testMain (argc, argv) instead.
#include GRAMMAR_HEADER

#include <fstream>
#include <iostream>

int
main (int argc, char** argv)
{
    if (argc < 2)
    {
        std::cerr << "usage: " << argv[0] << " <input>\n";
        return 2;
    }
    // the outputs have what goes to stdout and stderr in order
    std::cout << std::unitbuf;
#ifdef GRAMMAR_HAS_MAIN
    return GRAMMAR_CLASS::testMain (argc, argv);
#else
    std::ifstream in (argv[1], std::ios::binary);
    if (!in)
    {
        std::cerr << "cannot open " << argv[1] << "\n";
        return 2;
    }
    GRAMMAR_CLASS parser;
    parser.yySetInput (in);
    if (parser.yyParse () > 0)
    {
        std::cerr << "parser: fatal error!\n";
        return 1;
    }
    return 0;
#endif
}
