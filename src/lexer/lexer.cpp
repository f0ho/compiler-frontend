#include "fa/lexer/lexer.h"

#include<cstddef>
#include<string>
#include<utility>

#include<fmt/format.h>

#include "fa/common/operator_table.h"
#include "fa/lexer/keywords.h"
#include "lexer/detail/ascii.h"

namespace fa{

using detail::is_bracket;
using detail::is_literal;
using detail::is_number;

namespace{

// 最长匹配：先按可用字符数从长到短试，命中即返回；只看，不移动游标。
// 符号集合完全来自 kOperatorTable（operator_table.h），这里不再维护第二份列表。
[[nodiscard]] std::string_view match_operator(const Cursor<char>& it){
    std::size_t available = 0;
    while (available < kMaxOperatorLength && it.has(available)) ++available;

    for (std::size_t length = available; length > 0; --length){
        const std::string_view candidate(it.ptr(), length);
        if (is_operator_symbol(candidate)) return candidate;
    }
    return {};
}

}  // namespace

Lexer::Lexer(Source source)
    : _source(std::make_unique<Source>(std::move(source))),
      _it(_source->view()){
}

std::optional<Token> Lexer::next(){
    skip_trivia();
    if (!_it.has()) return std::nullopt;

    const char c = _it.peek();
    std::optional<Token> token;

    // 数字优先于标识符：is_literal 包含数字，先判数字才能保证标识符不以数字开头。
    if (is_number(c)){
        token = lex_number();
    } else if (is_literal(c)){
        token = lex_identifier();
    } else if (c == '\'' || c == '\"'){
        token = lex_string();
    } else if (is_bracket(c)){
        token = lex_punctuation(TokenType::Bracket);
    } else if (c == '.' && _it.has(1) && is_number(_it.peek(1))){
        token = lex_number();
    } else if ((c == '+' || c == '-') && expects_operand() && _it.has(1)){
        // 只有"需要操作数"且后面确实跟着数字（或 '.'+数字）时，符号才属于数字字面量。
        const char n = _it.peek(1);
        if (is_number(n) || (n == '.' && _it.has(2) && is_number(_it.peek(2)))){
            token = lex_number();
        }
    }

    // 运算符集合由 kOperatorTable 决定；';' 是语句分隔符，不在表里，单独处理。
    if (!token) token = lex_operator();
    if (!token && c == ';') token = lex_punctuation(TokenType::Operator);

    if (!token) fail(fmt::format("unexpected character '{}'", c));

    note_token(*token);
    return token;
}

std::vector<Token> Lexer::tokenize(){
    std::vector<Token> tokens;
    while (auto token = next()) tokens.push_back(*token);
    return tokens;
}

bool Lexer::at_end() const{
    // "没有剩余 token"：剩下的只有空白/注释也算走到头（用游标副本向前看，不改 _it）。
    Cursor<char> probe = _it;
    advance_trivia(probe);
    return !probe.has();
}

void Lexer::skip_trivia(){
    advance_trivia(_it);
}

void Lexer::advance_trivia(Cursor<char>& it) const{
    while (it.has()){
        const char c = it.peek();
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r'){
            it.next();
            continue;
        }
        if (c != '/' || !it.has(1)) break;

        if (it.peek(1) == '/'){
            // 行注释：吃到换行为止（换行留给下一轮跳过）
            it.next();
            it.next();
            while (it.has() && it.peek() != '\n') it.next();
            continue;
        }

        if (it.peek(1) == '*'){
            // 块注释：吃到 "*/" 为止，允许跳行
            const char* begin = it.ptr();
            it.next();
            it.next();
            bool closed = false;
            while (it.has()){
                if (it.peek() == '*' && it.has(1) && it.peek(1) == '/'){
                    it.next();
                    it.next();
                    closed = true;
                    break;
                }
                it.next();
            }
            if (!closed) fail("unterminated block comment", begin);
            continue;
        }

        break;
    }
}

bool Lexer::expects_operand() const{
    return _operand_expected;
}

void Lexer::note_token(const Token& token){
    switch (token.type){
        // 这几个 token 自己就是一个完整的操作数，后面不该再跟带符号的字面量。
        case TokenType::Variable:
        case TokenType::String:
        case TokenType::Bool:
        case TokenType::Float:
        case TokenType::Integer:
            _operand_expected = false;
            break;
        // 开括号后面期待操作数，闭括号后面不期待。
        case TokenType::Bracket:
            _operand_expected = !(token.value == ")" || token.value == "}");
            break;
        // 运算符、关键字（return / if ...）后面期待操作数。
        case TokenType::Operator:
        case TokenType::Keyword:
            _operand_expected = true;
            break;
    }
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

Token Lexer::lex_punctuation(TokenType type){
    const char* begin = _it.ptr();
    _it.next();
    return Token(type, std::string_view(begin, 1));
}

std::optional<Token> Lexer::lex_operator(){
    const std::string_view matched = match_operator(_it);
    if (matched.empty()) return std::nullopt;

    const char* begin = _it.ptr();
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
