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
#include "reader/libclang.hpp"

#include <cctype>

namespace cookcc
{
    std::string
    toString (CXString s)
    {
        const char* c = clang_getCString (s);
        std::string result = c ? c : "";
        clang_disposeString (s);
        return result;
    }

    std::string
    libclangVersion ()
    {
        return toString (clang_getClangVersion ());
    }

    int
    libclangMajorVersion (const std::string& version)
    {
        // the number after "version ", as in "clang version 22.1.8"
        const std::string key = "version ";
        std::string::size_type pos = version.find (key);
        if (pos == std::string::npos)
        {
            return 0;
        }
        int major = 0;
        for (pos += key.size ();
             pos < version.size () && std::isdigit ((unsigned char)version[pos]); ++pos)
        {
            major = major * 10 + (version[pos] - '0');
        }
        return major;
    }

    std::string
    checkLibclangVersion (const std::string& version)
    {
        if (libclangMajorVersion (version) >= MIN_LIBCLANG_MAJOR)
        {
            return "";
        }
        // the version number as written, such as 21.1.8
        std::string found = version;
        const std::string key = "version ";
        std::string::size_type pos = version.find (key);
        if (pos != std::string::npos)
        {
            pos += key.size ();
            std::string::size_type end = version.find (' ', pos);
            found = version.substr (pos, end == std::string::npos ? std::string::npos : end - pos);
        }
        if (found.empty ())
        {
            found = "an unknown version";
        }
        return "cookcc-cpp needs libclang " + std::to_string (MIN_LIBCLANG_MAJOR) +
               " or newer; found " + found;
    }
}
