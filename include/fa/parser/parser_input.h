#pragma once
#include<cstddef>
#include<span>
#include<string_view>

#include "fa/common/cursor.h"
#include "fa/lexer/token.h"

namespace fa{

// Parser 的 token 输入层：负责所有“原始 token 流”的事情，
// 让 Parser 只关注当前 token 能组成什么表达式。
//
//   peek/next/has  token 窥视与前进
//   next_match     消费并校验 token（按文本或类型）
//   position/ptr/rest  游标位置查询
class ParserInput{
public:
    explicit ParserInput(std::span<const Token> tokens);

    // 从当前位置起是否还剩至少 n+1 个 token；越界或 n 溢出时返回 false。
    [[nodiscard]] bool has(std::size_t n = 0) const;
    // 返回当前位置之后的第 n 个 token。若 !has(n)，抛出 ParserException。
    [[nodiscard]] const Token& peek(std::size_t n = 0) const;
    // 消费并返回当前 token。若已到输入末尾，抛出 ParserException。
    Token next();

    // 消费当前 token，并要求它的文本等于 s；否则抛出 ParserException。
    Token next_match(std::string_view s);
    // 消费当前 token，并要求它的类型等于 type；否则抛出 ParserException。
    Token next_match(TokenType type);

    [[nodiscard]] std::size_t position() const;
    [[nodiscard]] const Token* ptr() const;
    [[nodiscard]] std::span<const Token> rest() const;

private:
    Cursor<Token> _cursor;
};
}
