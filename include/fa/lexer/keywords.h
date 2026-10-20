#pragma once
#include<array>
#include<string_view>

namespace fa{
inline constexpr std::array<std::string_view, 7> Keywords = {
    "if", "else", "for", "while", "fn", "reutrn", "var"
};
inline bool is_keyword(std::string_view word){
    for(auto k : Keywords) if (word == k) return true;
    return false;
}
}
