#include "fa/lexer/lexer.h"

#include "fa/common/alpha_helper.h"
#include "fa/lexer/keywords.h"
#include "fa/lexer/lexical_exception.h"

namespace fa{

Token Lexer::make_kw_or_var(Cursor<char>& it){
   const char* begin = it.ptr();

   while(it.has() && fa::is_literal(it.peek())) it.next();

   std::string_view word(begin, static_cast<std::size_t>(it.ptr() - begin));

   if (word == "true" || word == "false") return Token(TokenType::Bool, word);

   return Token(is_keyword(word) ? TokenType::Keyword : TokenType::Variable, word);
}

Token Lexer::make_string(Cursor<char>& it){
    const char* begin = it.ptr();
    int state = 0;
    while(it.has()){
        char c = it.next();
        switch (state){
            case 0:
                if (c == '\'') state = 1;
                if (c == '\"') state = 2;
                break;
            case 1:
                if (c == '\'') {
                    std::string_view word(begin + 1, static_cast<std::size_t>(it.ptr() - begin - 2));
                    return Token(TokenType::String, word);
                }
                break;

            case 2:
                if (c == '\"') {
                    std::string_view word(begin + 1, static_cast<std::size_t>(it.ptr() - begin - 2));
                    return Token(TokenType::String, word);
                }
        }
    }
    throw fa::LexicalException('a');
}

Token Lexer::make_op(Cursor<char>& it){
    const char* begin = it.ptr();
    int state = 0;

    // 多读了一个字符但无法组成更长的运算符时，回退并返回单字符运算符。
    auto single = [&it, begin]() {
        it.put_back();
        return Token(TokenType::Operator, std::string_view(begin, 1));
    };

    while(it.has()){
        char c = it.next();

        switch (state){
            case 0:
                switch (c){
                    case '+': state = 1; break;
                    case '-': state = 2; break;
                    case '*': state = 3; break;
                    case '/': state = 4; break;
                    case '=': state = 5; break;
                    case '>': state = 6; break;
                    case '<': state = 7; break;
                    case '!': state = 8; break;
                    case '%': state = 9; break;
                    case '&': state = 10; break;
                    case '|': state = 11; break;
                    case '^': state = 12; break;
                    case '~': return Token(TokenType::Operator, "~");
                    case ',': return Token(TokenType::Operator, ",");
                    case ';': return Token(TokenType::Operator, ";");
                    default:
                        it.put_back();
                        throw fa::LexicalException(c);
                }
                break;

            case 1:
                switch (c){
                    case '+': return Token(TokenType::Operator, "++");
                    case '=': return Token(TokenType::Operator, "+=");
                    default: return single();
                }

            case 2:
                switch (c){
                    case '-': return Token(TokenType::Operator, "--");
                    case '=': return Token(TokenType::Operator, "-=");
                    default: return single();
                }

            case 3:
                switch (c){
                    case '=': return Token(TokenType::Operator, "*=");
                    default: return single();
                }

            case 4:
                switch (c){
                    case '=': return Token(TokenType::Operator, "/=");
                    default: return single();
                }

            case 5:
                switch (c){
                    case '=': return Token(TokenType::Operator, "==");
                    default: return single();
                }

            case 6:
                switch (c){
                    case '=': return Token(TokenType::Operator, ">=");
                    case '>': state = 13; break;
                    default: return single();
                }
                break;

            case 7:
                switch (c){
                    case '=': return Token(TokenType::Operator, "<=");
                    case '<': state = 14; break;
                    default: return single();
                }
                break;

            case 8:
                switch (c){
                    case '=': return Token(TokenType::Operator, "!=");
                    default: return single();
                }

            case 9:
                switch (c){
                    case '=': return Token(TokenType::Operator, "%=");
                    default: return single();
                }

            case 10:
                switch (c){
                    case '&': return Token(TokenType::Operator, "&&");
                    case '=': return Token(TokenType::Operator, "&=");
                    default: return single();
                }

            case 11:
                switch (c){
                    case '|': return Token(TokenType::Operator, "||");
                    case '=': return Token(TokenType::Operator, "|=");
                    default: return single();
                }

            case 12:
                switch (c){
                    case '=': return Token(TokenType::Operator, "^=");
                    default: return single();
                }

            case 13:  // 已读入 ">>"
                switch (c){
                    case '=': return Token(TokenType::Operator, ">>=");
                    default:
                        it.put_back();
                        return Token(TokenType::Operator, ">>");
                }

            case 14:  // 已读入 "<<"
                switch (c){
                    case '=': return Token(TokenType::Operator, "<<=");
                    default:
                        it.put_back();
                        return Token(TokenType::Operator, "<<");
                }
        }
    }

    // 输入结束时，当前状态对应的单字符运算符仍然有效。
    switch (state){
        case 1: return Token(TokenType::Operator, "+");
        case 2: return Token(TokenType::Operator, "-");
        case 3: return Token(TokenType::Operator, "*");
        case 4: return Token(TokenType::Operator, "/");
        case 5: return Token(TokenType::Operator, "=");
        case 6: return Token(TokenType::Operator, ">");
        case 7: return Token(TokenType::Operator, "<");
        case 8: return Token(TokenType::Operator, "!");
        case 9: return Token(TokenType::Operator, "%");
        case 10: return Token(TokenType::Operator, "&");
        case 11: return Token(TokenType::Operator, "|");
        case 12: return Token(TokenType::Operator, "^");
        case 13: return Token(TokenType::Operator, ">>");
        case 14: return Token(TokenType::Operator, "<<");
        default: throw fa::LexicalException('\0');
    }
}

Token Lexer::make_num(Cursor<char>& it){
    const char* begin = it.ptr();
    int state = 0;

    // 接受当前已读入的字符（不含结束状态多读的那一个）。
    auto accept = [begin, &it](TokenType type) {
        std::string_view value(begin, static_cast<std::size_t>(it.ptr() - begin));
        return Token(type, value);
    };

    // any（既不是数字也不是 '.'）作为结束符：回退它并接受当前数字。
    auto accept_back = [&accept, &it](TokenType type) {
        it.put_back();
        return accept(type);
    };

    while(it.has()){
        char c = it.next();

        switch (state){
            case 0:
                if (c == '0') state = 1;
                else if (c == '+' || c == '-') state = 3;
                else if (c == '.') state = 5;
                else if (c >= '1' && c <= '9') state = 2;
                else {
                    it.put_back();
                    throw fa::LexicalException(c);
                }
                break;

            case 1:
                if (c == '0') state = 1;
                else if (c >= '1' && c <= '9') state = 2;
                else if (c == '.') state = 4;
                else return accept_back(TokenType::Integer);
                break;

            case 2:
                if (is_number(c)) state = 2;
                else if (c == '.') state = 4;
                else return accept_back(TokenType::Integer);
                break;

            case 3:
                if (is_number(c)) state = 2;
                else if (c == '.') state = 5;
                else {
                    it.put_back();
                    throw fa::LexicalException(c);
                }
                break;

            case 4:  // "<digits>."
                if (is_number(c)) state = 20;
                else if (c == '.') {
                    it.put_back();
                    throw fa::LexicalException(c);
                }
                else return accept_back(TokenType::Float);
                break;

            case 5:  // "<sign>."
                if (is_number(c)) state = 20;
                else {
                    it.put_back();
                    throw fa::LexicalException(c);
                }
                break;

            case 20:  // "<digits>.<digits>"
                if (is_number(c)) state = 20;
                else if (c == '.') {
                    it.put_back();
                    throw fa::LexicalException(c);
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
        default: throw fa::LexicalException('\0');
    }
}
}
