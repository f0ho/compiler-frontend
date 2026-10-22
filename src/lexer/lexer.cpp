#include "fa/lexer/lexer.h"

#include<cstddef>
#include<string>
#include<utility>

#include<fmt/format.h>

#include "fa/lexer/keywords.h"
#include "lexer/detail/ascii.h"

namespace fa{

using detail::is_literal;
using detail::is_number;
using detail::is_operator;

namespace{

// 运算符表：最长匹配优先（3 字符 -> 2 字符 -> 1 字符）。
// 加新运算符只改这里，不改控制流。
constexpr std::string_view kThreeCharOperators[] = {
    "<<=", ">>="
};

constexpr std::string_view kTwoCharOperators[] = {
    "++", "--", "+=", "-=", "*=", "/=", "%=", "==", "!=", ">=", "<=",
    "&&", "||", "&=", "|=", "^=", "<<", ">>"
};

constexpr std::string_view kOneCharOperators[] = {
    "+", "-", "*", "/", "%", "=", ">", "<", "!", "&", "|", "^", "~", ",", ";"
};

// 尝试在当前位置匹配表中的某个运算符（只看，不移动游标）。
template <std::size_t N>
[[nodiscard]] bool match_operator(Cursor<char>& it, const std::string_view (&table)[N],
                                  std::string_view& matched){
    for (std::string_view op : table){
        if (!it.has(op.size() - 1)) continue;
        bool ok = true;
        for (std::size_t i = 0; i < op.size(); ++i){
            if (it.peek(i) != op[i]) { ok = false; break; }
        }
        if (ok){
            matched = op;
            return true;
        }
    }
    return false;
}

}  // namespace

Lexer::Lexer(Source source)
    : _source(std::make_unique<Source>(std::move(source))),
      _it(_source->view()){
}

std::optional<Token> Lexer::next(){
    skip_whitespace();
    if (!_it.has()) return std::nullopt;

    const char c = _it.peek();
    std::optional<Token> token;

    if (is_literal(c)){
        token = lex_identifier();
    } else if (is_number(c)){
        token = lex_number();
    } else if (c == '\'' || c == '\"'){
        token = lex_string();
    } else if (c == '.' && _it.has(1) && is_number(_it.peek(1))){
        token = lex_number();
    } else if ((c == '+' || c == '-') && expects_operand() && _it.has(1)){
        // 只有"需要操作数"且后面确实跟着数字（或 '.'+数字）时，符号才属于数字字面量。
        const char n = _it.peek(1);
        if (is_number(n) || (n == '.' && _it.has(2) && is_number(_it.peek(2)))){
            token = lex_number();
        }
    }

    if (!token && (is_operator(c) || c == ',' || c == ';')) token = lex_operator();

    if (!token) fail(fmt::format("unexpected character '{}'", c));

    _prev = token->type;
    return token;
}

std::vector<Token> Lexer::tokenize(){
    std::vector<Token> tokens;
    while (auto token = next()) tokens.push_back(*token);
    return tokens;
}

bool Lexer::at_end() const{
    // "没有剩余 token"：剩下的只有空白也算走到头（只向前看，不移动游标）。
    for (std::size_t n = 0; _it.has(n); ++n){
        const char c = _it.peek(n);
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') return false;
    }
    return true;
}

void Lexer::skip_whitespace(){
    while (_it.has()){
        const char c = _it.peek();
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') break;
        _it.next();
    }
}

bool Lexer::expects_operand() const{
    if (!_prev.has_value()) return true;
    return *_prev == TokenType::Operator;
}

SourceLocation Lexer::location_of(const char* at) const{
    const std::string_view text = _source->view();
    const char* p = at != nullptr ? at : _it.ptr();
    const std::size_t offset = static_cast<std::size_t>(p - text.data());

    // 只在报错路径上调用，直接从头数行/列即可，不需要缓存。
    std::size_t line = 1;
    std::size_t column = 1;
    for (std::size_t i = 0; i < offset && i < text.size(); ++i){
        if (text[i] == '\n'){
            ++line;
            column = 1;
        } else {
            ++column;
        }
    }
    return SourceLocation{.offset = offset, .line = line, .column = column};
}

void Lexer::fail(std::string message, const char* at) const{
    throw LexicalException(std::move(message), location_of(at));
}

Token Lexer::lex_identifier(){
    const char* begin = _it.ptr();
    while (_it.has() && is_literal(_it.peek())) _it.next();

    const std::string_view word(begin, static_cast<std::size_t>(_it.ptr() - begin));

    if (word == "true" || word == "false") return Token(TokenType::Bool, word);

    return Token(is_keyword(word) ? TokenType::Keyword : TokenType::Variable, word);
}

Token Lexer::lex_string(){
    const char* begin = _it.ptr();
    const char quote = _it.next();  // 引号由 next() 分派时确认

    while (_it.has()){
        if (_it.next() == quote){
            const std::size_t length = static_cast<std::size_t>(_it.ptr() - begin - 2);
            return Token(TokenType::String, std::string_view(begin + 1, length));
        }
    }
    fail("unterminated string literal", begin);
}

Token Lexer::lex_operator(){
    const char* begin = _it.ptr();
    std::string_view matched;

    if (!match_operator(_it, kThreeCharOperators, matched) &&
        !match_operator(_it, kTwoCharOperators, matched) &&
        !match_operator(_it, kOneCharOperators, matched)){
        fail(fmt::format("unexpected character '{}'", _it.peek()));
    }

    for (std::size_t i = 0; i < matched.size(); ++i) _it.next();
    return Token(TokenType::Operator, std::string_view(begin, matched.size()));
}

Token Lexer::lex_number(){
    const char* begin = _it.ptr();
    int state = 0;

    // 接受已经读入的字符（不含结束状态多读的那一个）。
    auto accept = [this, begin](TokenType type) {
        return Token(type, std::string_view(begin, static_cast<std::size_t>(_it.ptr() - begin)));
    };

    // 结束符不是数字也不是 '.'：回退它并接受当前数字。
    auto accept_back = [this, &accept](TokenType type) {
        _it.put_back();
        return accept(type);
    };

    while (_it.has()){
        const char c = _it.next();

        switch (state){
            case 0:
                if (c == '0') state = 1;
                else if (c == '+' || c == '-') state = 3;
                else if (c == '.') state = 5;
                else if (is_number(c)) state = 2;
                else {
                    _it.put_back();
                    fail(fmt::format("unexpected character '{}' in number", c));
                }
                break;

            case 1:  // "0"
                if (c == '0') state = 1;
                else if (is_number(c)) state = 2;
                else if (c == '.') state = 4;
                else return accept_back(TokenType::Integer);
                break;

            case 2:  // "1".."9"
                if (is_number(c)) state = 2;
                else if (c == '.') state = 4;
                else return accept_back(TokenType::Integer);
                break;

            case 3:  // "<sign>"
                if (is_number(c)) state = 2;
                else if (c == '.') state = 5;
                else {
                    _it.put_back();
                    // 防御性分支：next() 只在符号后面确实有数字时才进到这里。
                    fail(fmt::format("expected digit or '.' after sign, got '{}'", c));
                }
                break;

            case 4:  // "<digits>."
                if (is_number(c)) state = 20;
                else if (c == '.') {
                    _it.put_back();
                    fail("unexpected second '.' in number");
                }
                else return accept_back(TokenType::Float);
                break;

            case 5:  // "<sign>."
                if (is_number(c)) state = 20;
                else {
                    _it.put_back();
                    // 防御性分支：同上。
                    fail(fmt::format("expected digit after '.', got '{}'", c));
                }
                break;

            case 20:  // "<digits>.<digits>"
                if (is_number(c)) state = 20;
                else if (c == '.') {
                    _it.put_back();
                    fail("unexpected second '.' in number");
                }
                else return accept_back(TokenType::Float);
                break;
        }
    }

    // 输入结束：落在接受态就接受，否则报错。
    switch (state){
        case 1:
        case 2: return accept(TokenType::Integer);
        case 4:
        case 20: return accept(TokenType::Float);
        default: fail("unexpected end of input in number");
    }
}
}
