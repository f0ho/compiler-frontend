#pragma once
#include<array>
#include<string_view>

namespace fa{
// 语言关键字 + 类型名。token.h 的 Token::is_type() 依赖 int/bool/float/string
// 被切成 Keyword；两处名单必须一致。
inline constexpr std::array<std::string_view, 13> kKeywords = {
    "if", "else", "for", "while", "fn", "return", "var",
    "int", "bool", "float", "string", "break", "continue"
};

[[nodiscard]] constexpr bool is_keyword(std::string_view word){
    for (auto k : kKeywords) if (word == k) return true;
    return false;
}
}
