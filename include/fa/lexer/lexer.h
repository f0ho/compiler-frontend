#pragma once
#include<memory>
#include<optional>
#include<vector>

#include "fa/lexer/lexer_input.h"
#include "fa/lexer/lexical_exception.h"
#include "fa/lexer/source.h"
#include "fa/lexer/source_location.h"
#include "fa/lexer/token.h"

namespace fa{

// 词法分析器：把 Source 切成 Token 流。
// 注意：返回的 Token::value 指向 Lexer 内部的 Source buffer，
//       所以 Lexer 必须在 Token 的使用期间保持存活。
class Lexer{
public:
    explicit Lexer(Source source);

    // 跳过空白与注释后返回下一个 token；输入耗尽时返回 std::nullopt。
    [[nodiscard]] std::optional<Token> next();

    // 一次性取出全部 token；末尾总会追加一个 TokenType::End 哨兵。
    [[nodiscard]] std::vector<Token> tokenize();

    // 是否已经没有剩余 token（剩下的只有空白/注释也算走到头）。
    [[nodiscard]] bool at_end() const;

private:
    Token lex_identifier();
    Token lex_number();
    Token lex_string();
    // 匹配运算符表（kPrecedenceTable / kUnaryOperators）里最长的运算符；当前位置不是运算符时返回 nullopt。
    [[nodiscard]] std::optional<Token> lex_operator();
    // 单字符标点：括号、分号、逗号。
    Token lex_punctuation(TokenType type);

    // 记录这个 token 之后"是否期待操作数"，供 '+' / '-' 的归属判断使用。
    void note_token(const Token& token);

    // 当前位置是否是一个数字字面量的开头（含符号、'.' 开头的情况）。
    [[nodiscard]] bool starts_number() const;

    [[nodiscard]] bool expects_operand() const;

    // 构造带位置的 LexicalException 并抛出。
    [[noreturn]] void fail(std::string message) const;
    [[noreturn]] void fail(std::string message, SourceLocation where) const;

    // 用 unique_ptr 持有 Source：buffer 地址在移动 Lexer 后仍然有效，
    // _it 里的 span 不会悬空，因此保持 Rule of Zero（不写析构/拷贝/移动）。
    std::unique_ptr<Source> _source;
    LexerInput _it;
    // 文件开头视为"需要操作数"，这样 "-1" 的符号会并入数字字面量。
    bool _operand_expected = true;
};
}
