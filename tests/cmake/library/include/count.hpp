#pragma once

#include <string_view>

struct Count
{
    int value;
};

Count countWords (std::string_view text);
