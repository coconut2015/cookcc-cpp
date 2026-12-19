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
#ifndef COOKCC_COOKCC_RUNNER_HPP
#define COOKCC_COOKCC_RUNNER_HPP

#include <string>

namespace cookcc::runner
{
    /**
     * Finds the CookCC jar to use: the one given on the command line, else the COOKCC_JAR
     * environment variable.
     *
     * @param   fromCommandLine
     *          the jar given on the command line; empty if none.
     * @param   jar
     *          receives the jar.
     * @return  an empty string on success, otherwise the error.
     */
    std::string findJar (const std::string& fromCommandLine, std::string& jar);

    /**
     * The java command to run.
     *
     * @return  $JAVA_HOME/bin/java when JAVA_HOME is set, otherwise java from the PATH.
     */
    std::string javaCommand ();

    /**
     * Runs "java -jar <jar> -lang xtx -o <temp> <temp .xcc>" on the .xcc text. CookCC exits with 1
     * when the grammar has errors, and still writes the XTX with the messages; that is a success
     * here.
     *
     * @param   jar
     *          the CookCC jar.
     * @param   xcc
     *          the text of the .xcc file.
     * @param   xtx
     *          receives the XTX.
     * @return  an empty string on success, otherwise the error.
     */
    std::string run (const std::string& jar, const std::string& xcc, std::string& xtx);
}

#endif
