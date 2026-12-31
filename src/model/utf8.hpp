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
    inline std::size_t
    decodeUtf8 (std::string_view text, std::size_t at, unsigned long& cp)
    {
        unsigned char lead = (unsigned char)text[at];
        if (lead < 0x80)
        {
            cp = lead;
            return 1;
        }
        std::size_t length = lead >= 0xf0 ? 4 : lead >= 0xe0 ? 3 : 2;
        if (lead < 0xc2 || lead > 0xf4 || text.size () - at < length)
        {
            return 0;
        }
        cp = lead & (0x7fu >> length);
        for (std::size_t i = 1; i < length; ++i)
        {
            unsigned char c = (unsigned char)text[at + i];
            if ((c & 0xc0) != 0x80)
            {
                return 0;
            }
            cp = cp << 6 | (c & 0x3fu);
        }
        bool tooLong = (length == 3 && cp < 0x800) || (length == 4 && cp < 0x10000);
        return tooLong || (cp >= 0xd800 && cp <= 0xdfff) || cp > 0x10ffff ? 0 : length;
    }
}
