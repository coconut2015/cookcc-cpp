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

#include <cstddef>
#include <string_view>

namespace cookcc
{
    /**
     * Decodes one character of UTF-8 text.
     *
     * @param   text
     *          the text.
     * @param   at
     *          the place of the first byte of the character, which is in the text.
     * @param   cp
     *          set to the code point.
     * @return  the number of bytes, or 0 if the bytes there are not a character: cut off, longer
     *          than needed, half of a surrogate pair, or above U+10FFFF.
     */
    std::size_t decodeUtf8 (std::string_view text, std::size_t at, unsigned long& cp);
}
