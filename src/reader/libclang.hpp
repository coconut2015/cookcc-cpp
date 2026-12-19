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

#include <clang-c/Index.h>

#include <string>

namespace cookcc
{
    /**
     * Converts a libclang string to std::string and disposes of it.
     *
     * @param   s
     *          the libclang string. It cannot be used afterwards.
     * @return  the copy.
     */
    std::string toString (CXString s);

    /**
     * The version of the libclang the tool runs with.
     *
     * @return  the version as libclang reports it, for example "Ubuntu clang version 22.1.8 (...)".
     */
    std::string libclangVersion ();

    /**
     * The major version number in a libclang version string.
     *
     * @param   version
     *          the version string.
     * @return  the number, or 0 if there is none.
     */
    int libclangMajorVersion (const std::string& version);

    /** the oldest libclang the tool supports (PLAN.md decision 2) */
    inline constexpr int MIN_LIBCLANG_MAJOR = 22;

    /**
     * Checks a libclang version string against MIN_LIBCLANG_MAJOR.
     *
     * @param   version
     *          the version string.
     * @return  an empty string if the version is supported, otherwise the error message.
     */
    std::string checkLibclangVersion (const std::string& version);
}
