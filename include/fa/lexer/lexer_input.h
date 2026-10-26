#pragma once
#include<cstddef>
#include<span>

#include "fa/common/cursor.h"
#include "fa/lexer/source_location.h"

namespace fa{

// Lexer 的字符输入层：负责所有“原始字符流”的事情，
// 让 Lexer 只关注当前字符能组成什么 token。
//
//   peek/next/has  字符窥视与前进
//   location       维护 offset / line / column
//   skip_trivia    跳过空白、行注释、块注释
class LexerInput{
public:
    explicit LexerInput(std::span<const char> source);

    // 从当前位置起是否还剩至少 n+1 个字符；越界或 n 溢出时返回 false。
    [[nodiscard]] bool has(std::size_t n = 0) const;
    // 返回当前位置之后的第 n 个字符。若 !has(n)，抛出 LexicalException。
    [[nodiscard]] char peek(std::size_t n = 0) const;
    // 消费并返回当前字符。若已到输入末尾，抛出 LexicalException。
    char next();

    // 跳过空白与注释。未闭合的块注释会抛出 LexicalException。
    void skip_trivia();

    [[nodiscard]] SourceLocation location() const;
    [[nodiscard]] std::size_t position() const;
    [[nodiscard]] const char* ptr() const;
    [[nodiscard]] std::span<const char> rest() const;

private:
    Cursor<char> _cursor;
    std::size_t _line = 1;
    std::size_t _column = 1;
};
}
