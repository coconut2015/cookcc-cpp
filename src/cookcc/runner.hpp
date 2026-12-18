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
     * The CookCC jar to use: the one given on the command line, else the COOKCC_JAR environment
     * variable.
     *
     * @return  an empty string on success, otherwise the error
     */
    std::string findJar (const std::string& fromCommandLine, std::string& jar);

    /**
     * The java command: $JAVA_HOME/bin/java when JAVA_HOME is set, otherwise java from the PATH.
     */
    std::string javaCommand ();

    /**
     * Runs "java -jar <jar> -lang xtx -o <temp> <temp .xcc>" on the .xcc text and returns the
     * XTX it wrote. CookCC exits with 1 when the grammar has errors, and still writes the XTX
     * with the messages; that is a success here.
     *
     * @return  an empty string on success, otherwise the error
     */
    std::string run (const std::string& jar, const std::string& xcc, std::string& xtx);
}

#endif
