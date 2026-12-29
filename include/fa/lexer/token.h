#pragma once
#include<concepts>
#include<iostream>
#include<string>
#include<string_view>

namespace fa{
enum class TokenType{
    Keyword,
    String,
    Variable,
    Operator,
    Bracket,
    Bool,
    Float,
    Integer,
    End  // 哨兵：tokenize() 在末尾追加，value 为空
};

inline std::string_view to_string(TokenType token_type){
    switch(token_type){
        case TokenType::Keyword: return "keyword";
        case TokenType::String: return "string";
        case TokenType::Variable: return "variable";
        case TokenType::Operator: return "operator";
        case TokenType::Bracket: return "bracket";
        case TokenType::Bool: return "bool";
        case TokenType::Float: return "float";
        case TokenType::Integer: return "integer";
        case TokenType::End: return "end";
    }
    return "unknown";
}

inline std::ostream& operator<<(std::ostream& os, const TokenType& token_type){
    os << to_string(token_type);
    return os;
}

// 纯数据载体：value 自己持有一份文本（std::string），不再引用 Source 的 buffer。
// 因此 Token 可以脱离 Lexer/Source 独立存活，也能承载编译期合成的文本
// （比如 TAC 临时变量名 "t0"），不会出现 string_view 悬空。
struct Token{
    TokenType type;
    std::string value;

    // 接受任何能转成 string_view 的文本（字面量 / std::string / std::string_view），
    // 内部统一显式构造一份 std::string。
    template <typename S>
        requires std::convertible_to<S, std::string_view>
    Token(TokenType _type, const S& _value) : type(_type), value(_value){}

    Token() : type(TokenType::End){}

    friend std::ostream& operator<<(std::ostream& os, const Token& token){
        os << "Token " << token.type << " Value " << token.value;
        return os;
    }

    friend bool operator==(const Token& tk1, const Token& tk2){
        return tk1.type == tk2.type && tk1.value == tk2.value;
    }

    [[nodiscard]] bool is_valuable() const {
        return type == TokenType::Variable;
    }

    [[nodiscard]] bool is_scalar() const {
        return type == TokenType::Integer || type == TokenType::Float || type == TokenType::String || type == TokenType::Bool;
    }

    [[nodiscard]] bool is_type() const {
        return type == TokenType::Keyword && (value == "int" || value == "bool" || value == "float" || value == "string");
    }
};
}
