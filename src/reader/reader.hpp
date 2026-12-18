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
#pragma once

#include "model/diagnostics.hpp"
#include "model/grammar.hpp"

#include <string>
#include <vector>

namespace cookcc::reader
{
    /**
     * Parses a C++ header with libclang and reads the grammar class in it.
     *
     * @param   file        the header.
     * @param   clangArgs   the user's compiler flags (-I, -D, -std, ...). The reader adds its own
     *                      flags after them.
     * @param   grammar     receives the grammar.
     * @param   diags       receives the errors.
     * @return  true if the file holds one grammar class and there were no errors.
     */
    bool readGrammar (const std::string& file, const std::vector<std::string>& clangArgs,
                      model::Grammar& grammar, Diagnostics& diags);

    /**
     * The flags the reader passes to libclang: the user's flags, with -x c++ and a default
     * -std=c++17 before them unless they set one, and the reader's own flags after them.
     */
    std::vector<std::string> clangCommandLine (const std::vector<std::string>& userArgs);

    /**
     * The base class name in the file's [[cookcc::option (base = Name)]], found from its tokens
     * alone, before the file can be parsed: its #include of the generated header may not resolve
     * yet. Empty if there is none.
     */
    std::string findBaseOption (const std::string& file, const std::vector<std::string>& clangArgs);
}
