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
    Integer
};

inline std::ostream& operator<<(std::ostream& os, const TokenType& token_type){
    os << [&token_type]() {
            switch(token_type){
                case TokenType::Keyword: return "keyword";
                case TokenType::String: return "string";
                case TokenType::Variable: return "variable";
                case TokenType::Operator: return "operator";
                case TokenType::Bracket: return "bracket";
                case TokenType::Bool: return "bool";
                case TokenType::Float: return "float";
                case TokenType::Integer: return "integer";
            }
            return "unknown";
       }();
    return os;
}

struct Token{
    TokenType type;
    std::string_view value;

    Token(TokenType _type, std::string_view _value) : type(_type), value(_value){}

    friend std::ostream& operator<<(std::ostream& os, const Token& token){
        os << "Token " << token.type << " Value " << token.value;
        return os;
    }

    bool is_valuable(){
        return type == TokenType::Variable;
    }

    bool is_scalar(){
        return type == TokenType::Integer || type == TokenType::Float || type == TokenType::String || type == TokenType::Bool;
    }


};
}
