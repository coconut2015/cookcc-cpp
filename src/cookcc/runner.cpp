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
#include "cookcc/runner.hpp"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>

#ifdef _WIN32
#include <process.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace cookcc::runner
{
    namespace
    {
        namespace fs = std::filesystem;

#ifdef _WIN32
        int
        processId ()
        {
            return ::_getpid ();
        }

        /** quotes an argument for cmd.exe; a file name cannot have a '"' */
        std::string
        quote (const std::string& s)
        {
            return "\"" + s + "\"";
        }

        std::FILE*
        openPipe (const std::string& command)
        {
            // cmd.exe takes off the outer quotes
            return ::_popen (("\"" + command + "\"").c_str (), "rb");
        }

        /** the exit code of the command */
        int
        closePipe (std::FILE* pipe)
        {
            return ::_pclose (pipe);
        }
#else
        int
        processId ()
        {
            return ::getpid ();
        }

        std::FILE*
        openPipe (const std::string& command)
        {
            return ::popen (command.c_str (), "r");
        }

        /** the exit code of the command, or -1 if it was killed */
        int
        closePipe (std::FILE* pipe)
        {
            int status = ::pclose (pipe);
            return WIFEXITED (status) ? WEXITSTATUS (status) : -1;
        }

        /** quotes an argument for /bin/sh */
        std::string
        quote (const std::string& s)
        {
            std::string out = "'";
            for (char c : s)
            {
                if (c == '\'')
                {
                    out += "'\\''";
                }
                else
                {
                    out += c;
                }
            }
            return out + "'";
        }
#endif

        bool
        readFile (const fs::path& path, std::string& out)
        {
            std::ifstream in (path, std::ios::binary);
            if (!in)
            {
                return false;
            }
            std::ostringstream ss;
            ss << in.rdbuf ();
            out = ss.str ();
            return true;
        }

        /** a directory of its own for the files of one run, removed at the end */
        class TempDir
        {
        public:
            TempDir ()
            {
                std::error_code ec;
                fs::path base = fs::temp_directory_path (ec);
                if (ec)
                {
                    base = "/tmp";
                }
                for (int i = 0; i < 100 && m_path.empty (); ++i)
                {
                    fs::path p = base / ("cookcc-cpp-" + std::to_string (processId ()) + "-" +
                                         std::to_string (i));
                    if (fs::create_directory (p, ec))
                    {
                        m_path = p;
                    }
                }
            }

            ~TempDir ()
            {
                if (!m_path.empty ())
                {
                    std::error_code ec;
                    fs::remove_all (m_path, ec);
                }
            }

            TempDir (const TempDir&) = delete;
            TempDir& operator= (const TempDir&) = delete;

            const fs::path&
            path () const
            {
                return m_path;
            }

        private:
            fs::path m_path;
        };

        /** the last lines of CookCC's console output, for an error message */
        std::string
        tail (const std::string& output)
        {
            std::string s = output;
            while (!s.empty () && (s.back () == '\n' || s.back () == '\r' || s.back () == ' '))
            {
                s.pop_back ();
            }
            // a Java stack trace adds nothing for the user
            std::size_t trace = s.find ("\njava.");
            if (trace == std::string::npos)
            {
                trace = s.find ("\nException in thread");
            }
            if (trace != std::string::npos)
            {
                s.erase (trace);
            }
            return s.empty () ? "(no output)" : s;
        }
    }

    std::string
    findJar (const std::string& fromCommandLine, std::string& jar)
    {
        jar = fromCommandLine;
        const char* source = "--cookcc-jar";
        if (jar.empty ())
        {
            const char* env = std::getenv ("COOKCC_JAR");
            jar = env ? env : "";
            source = "COOKCC_JAR";
        }
        if (jar.empty ())
        {
            return "no CookCC jar: give it with --cookcc-jar <file> or the COOKCC_JAR "
                   "environment variable";
        }
        std::error_code ec;
        if (!fs::is_regular_file (jar, ec))
        {
            return std::string ("the CookCC jar '") + jar + "' (from " + source +
                   ") does not exist";
        }
        return "";
    }

    std::string
    javaCommand ()
    {
        const char* home = std::getenv ("JAVA_HOME");
        if (home && *home)
        {
            return (fs::path (home) / "bin" / "java").string ();
        }
        return "java";
    }

    std::string
    run (const std::string& jar, const std::string& xcc, std::string& xtx)
    {
        TempDir dir;
        if (dir.path ().empty ())
        {
            return "cannot make a temporary directory for CookCC";
        }
        fs::path in = dir.path () / "grammar.xcc";
        fs::path out = dir.path () / "grammar.xtx";
        {
            std::ofstream f (in, std::ios::binary);
            f << xcc;
            if (!f)
            {
                return "cannot write " + in.string ();
            }
        }

        std::string java = javaCommand ();
        std::string command = quote (java) + " -jar " + quote (jar) + " -lang xtx -eob off -o " +
                              quote (out.string ()) + " " + quote (in.string ()) + " 2>&1";
        std::FILE* pipe = openPipe (command);
        if (!pipe)
        {
            return "cannot run " + java;
        }
        std::string output;
        char buf[4096];
        std::size_t n;
        while ((n = std::fread (buf, 1, sizeof (buf), pipe)) > 0)
        {
            output.append (buf, n);
        }
        int code = closePipe (pipe);

        if (code == 127)
        {
            return "cannot run '" + java + "'; put Java 8 or newer on the PATH or set JAVA_HOME";
        }
        if (output.find ("unknown output language: xtx") != std::string::npos)
        {
            return "the CookCC jar '" + jar +
                   "' cannot write XTX (-lang xtx); cookcc-cpp needs CookCC 1.0.0 or newer";
        }
        if ((code == 0 || code == 1) && readFile (out, xtx))
        {
            return "";
        }
        return "CookCC failed (exit code " + std::to_string (code) + "):\n" + tail (output);
    }
}
