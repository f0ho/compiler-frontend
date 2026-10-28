#pragma once
#include<string_view>
#include<iostream>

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

// 纯数据载体：value 是 string_view，指向 Source 的 buffer，Source 必须比 Token 活得久。
struct Token{
    TokenType type;
    std::string_view value;

    Token(TokenType _type, std::string_view _value) : type(_type), value(_value){}

    // 结束哨兵：词法分析在 tokenize() 末尾追加，parser 也用它给"没有真实 token"
    // 的合成节点（如空程序的 Program）当锚点。故意不提供默认构造 —— 每个 Token
    // 都必须明确说明"我是谁、我来自哪里"。
    [[nodiscard]] static Token eof(){ return Token(TokenType::End, std::string_view{}); }

    friend std::ostream& operator<<(std::ostream& os, const Token& token){
        os << "Token " << token.type << " Value " << token.value;
        return os;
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
