#pragma once

// lexer 私有的 ASCII 字符分类，不对外暴露。
namespace fa::detail{

[[nodiscard]] constexpr bool is_letter(char c){
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

[[nodiscard]] constexpr bool is_number(char c){
    return c >= '0' && c <= '9';
}

[[nodiscard]] constexpr bool is_literal(char c){
    return is_letter(c) || c == '_';
}

[[nodiscard]] constexpr bool is_operator(char c){
    return c == '+' || c == '-' || c == '*' || c == '%' || c == '/' ||
           c == '=' || c == '!' || c == '<' || c == '>' ||
           c == '&' || c == '|' || c == '^' || c == '~';
}
}
