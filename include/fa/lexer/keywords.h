#pragma once
#include<array>
#include<string_view>

namespace fa{
inline constexpr std::array<std::string_view, 7> kKeywords = {
    "if", "else", "for", "while", "fn", "return", "var"
};

[[nodiscard]] constexpr bool is_keyword(std::string_view word){
    for (auto k : kKeywords) if (word == k) return true;
    return false;
}
}
