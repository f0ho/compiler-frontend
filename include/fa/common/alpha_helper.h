#pragma once

namespace fa{

constexpr bool is_letter(char c){
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

constexpr bool is_number(char c){
    return c >= '0' && c <= '9';
}

constexpr bool is_literal(char c){
    return is_letter(c) || c == '_';
}

constexpr bool is_operator(char c){
    return c == '+' || c == '-' || c == '*' || c == '%' || c == '/' ||
           c == '=' || c == '!' || c == '<' || c == '>' ||
           c == '&' || c == '|' || c == '^' || c == '~';
}
}

