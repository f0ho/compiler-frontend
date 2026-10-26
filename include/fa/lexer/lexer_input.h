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

    [[nodiscard]] bool has(std::size_t n = 0) const;
    // 调用前必须 has(n)；Debug 构建会断言。
    [[nodiscard]] char peek(std::size_t n = 0) const;
    // 调用前必须 has()；Debug 构建会断言。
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
