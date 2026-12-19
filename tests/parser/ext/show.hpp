// Writes values as CookCC's AST classes do: "null", the text of a token, or "@1 : [B, A]" for a node.
#pragma once

#include <string>
#include <type_traits>
#include <variant>

template <class T>
std::string
show (const T& value)
{
    if constexpr (std::is_same_v<T, std::monostate>)
    {
        return "null";
    }
    else if constexpr (std::is_same_v<T, std::string>)
    {
        return value;
    }
    else
    {
        // ASTNode or ASTListNode
        std::string r = std::string (value.getSymbolName ()) + " : [";
        for (const auto& child : value)
        {
            r += r.back () == '[' ? "" : ", ";
            r += std::visit ([] (const auto& v) { return show (v); }, child);
        }
        return r + "]";
    }
}
