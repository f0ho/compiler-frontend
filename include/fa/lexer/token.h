#pragma once
#include<string>
#include<iostream>

enum class TokenType{
    Keyword,
    String,
    Variable,
    Operator,
    Bracket,
    Bool,
    Float,
    Int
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
                case TokenType::Int: return "int";
            }
            return "unknown";
       }();
    return os;
}

struct Token{
    TokenType type;
    std::string value;
    
    Token(TokenType _type, std::string _value){
        type = _type;
        value = _value;
    }

    friend std::ostream& operator<<(std::ostream& os, const Token& token){
        os << "Token " << token.type << " Value " << token.value;
        return os;
    }
};
