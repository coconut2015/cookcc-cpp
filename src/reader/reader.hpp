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
#include <utility>
#include <vector>

namespace cookcc::reader
{
    /**
     * Parses a C++ header with libclang and reads the grammar class in it.
     *
     * @param   file
     *          the header.
     * @param   clangArgs
     *          the user's compiler flags (-I, -D, -std, ...). The reader adds its own flags after
     *          them.
     * @param   grammar
     *          receives the grammar.
     * @param   diags
     *          receives the errors.
     * @param   unsaved
     *          files given to libclang in memory, as (path, contents): they take the place of the
     *          files on disk, or of files that do not exist.
     * @return  true if the file holds one grammar class and there were no errors.
     */
    bool readGrammar (const std::string& file, const std::vector<std::string>& clangArgs,
                      model::Grammar& grammar, Diagnostics& diags,
                      const std::vector<std::pair<std::string, std::string>>& unsaved = {});

    /**
     * The flags the reader passes to libclang: the user's flags, with -x c++ and a default
     * -std=c++17 before them unless they set one, and the reader's own flags after them.
     *
     * @param   userArgs
     *          the user's compiler flags.
     * @return  all flags, in order.
     */
    std::vector<std::string> clangCommandLine (const std::vector<std::string>& userArgs);

    /**
     * The options that are needed before the grammar can be parsed.
     *
     * @author  Heng Yuan
     */
    struct EarlyOptions
    {
        /** base = Name; empty if not given */
        std::string base;
        /** output = "file", as written; empty if not given */
        std::string output;
    };

    /**
     * The base and output in the file's [[cookcc::option (...)]], found from its tokens alone,
     * before the file can be parsed: its #include of the generated header may not resolve yet.
     *
     * @param   file
     *          the file with the grammar class.
     * @param   clangArgs
     *          the user's compiler flags.
     * @return  the options; the ones that are not there are empty.
     */
    EarlyOptions findEarlyOptions (const std::string& file,
                                   const std::vector<std::string>& clangArgs);
}
