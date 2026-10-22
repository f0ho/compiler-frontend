#pragma once

// lexer 私有的 ASCII 字符分类，不对外暴露。
namespace fa::detail{

[[nodiscard]] constexpr bool is_letter(char c){
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

[[nodiscard]] constexpr bool is_number(char c){
    return c >= '0' && c <= '9';
}

// 标识符字符：字母、数字、下划线。
// 注意：它不能用来判断"标识符首字符"（数字也满足），首字符请用 is_letter || '_'。
[[nodiscard]] constexpr bool is_literal(char c){
    return is_letter(c) || is_number(c) || c == '_';
}

[[nodiscard]] constexpr bool is_operator(char c){
    return c == '+' || c == '-' || c == '*' || c == '%' || c == '/' ||
           c == '=' || c == '!' || c == '<' || c == '>' ||
           c == '&' || c == '|' || c == '^' || c == '~';
}

[[nodiscard]] constexpr bool is_bracket(char c){
    return c == '(' || c == ')' || c == '{' || c == '}';
}
}
