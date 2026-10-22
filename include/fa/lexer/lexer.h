#pragma once
#include<memory>
#include<optional>
#include<vector>

#include "fa/common/cursor.h"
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

    // 跳过空白后返回下一个 token；输入耗尽时返回 std::nullopt。
    [[nodiscard]] std::optional<Token> next();

    // 一次性取出全部 token。
    [[nodiscard]] std::vector<Token> tokenize();

    [[nodiscard]] bool at_end() const;

private:
    Token lex_identifier();
    Token lex_number();
    Token lex_string();
    Token lex_operator();

    void skip_whitespace();

    // 当前位置是否"需要一个操作数"：开头，或上一个 token 是运算符。
    // '+' / '-' 只有在需要操作数的位置才并入数字字面量，否则 "1-2" 会被切成 1 / -2。
    [[nodiscard]] bool expects_operand() const;

    [[nodiscard]] SourceLocation location_of(const char* at = nullptr) const;

    // 构造带位置的 LexicalException 并抛出。
    [[noreturn]] void fail(std::string message, const char* at = nullptr) const;

    // 用 unique_ptr 持有 Source：buffer 地址在移动 Lexer 后仍然有效，
    // _it 里的 span 不会悬空，因此保持 Rule of Zero（不写析构/拷贝/移动）。
    std::unique_ptr<Source> _source;
    Cursor<char> _it;
    std::optional<TokenType> _prev;
};
}
