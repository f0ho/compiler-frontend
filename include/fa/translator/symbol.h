#pragma once

#include<string>
#include<vector>
#include<memory>
#include<unordered_map>
#include<optional>

#include<fa/lexer/token.h>

namespace fa{

enum class SymbolType{
    KAddress,
    KImmediate,
    KLabel,
};

class SymbolTable;

class Symbol{

    public:
    Token _tk;
    SymbolType _type = SymbolType::KImmediate;
    int _offset = 0;
    int layer_offset = 0;

    SymbolTable* parent = nullptr;

    explicit Symbol(SymbolType type): _type(type){}

    Symbol() = default;

    SymbolType type() const { return _type; }
    SymbolTable* owner() const { return parent; }

    static Symbol create_label(Token tk){
        Symbol symbol(SymbolType::KLabel);
        symbol._tk = tk;
        return symbol;
    }

    static Symbol create_address(Token tk, int offset){
        Symbol symbol(SymbolType::KAddress);
        symbol._tk = tk;
        symbol._offset = offset;
        return symbol;

    }

    static Symbol create_immediate(Token tk){
        Symbol symbol(SymbolType::KImmediate);
        symbol._tk = tk;
        return symbol;
    }


};

class SymbolTable{

    std::vector<std::unique_ptr<SymbolTable>> children;
    std::vector<Symbol> symbols;
    int temp_index = 0;    // 临时变量命名计数：t0 / t1 / ...
    int offset_index = 0;  // 下一个可用的栈偏移（也用作地址符号的 offset）
    int level = 0;

    std::optional<Symbol> copy_from_table(Token tk, int layer_offset){
        for(auto& symbol : symbols){
            if(symbol._tk == tk) {
                Symbol s = symbol;
                s.layer_offset = layer_offset;
                return s;
            }
        }
        if(parent) return parent->copy_from_table(tk, layer_offset + 1);
        return std::nullopt;
     }

    public:
    SymbolTable* parent = nullptr;

    // 返回副本而不是内部引用：symbols 是 vector，push_back 扩容会让引用失效。
    Symbol add_symbol(Symbol symbol){
        symbol.parent = this;
        symbols.push_back(std::move(symbol));
        return symbols.back();
    }

    void add_child(std::unique_ptr<SymbolTable> child){
        child->parent = this;
        child->level = level + 1;
        children.push_back(std::move(child));

    }

    bool exists(Token tk) const {
        for(const auto& symbol : symbols) if(symbol._tk == tk) return true;
        if(parent) return parent->exists(tk);

        return false;
    }

    Symbol create_symbol(Token tk){
        if(tk.is_scalar()) return add_symbol(Symbol::create_immediate(std::move(tk)));

        if(std::optional<Symbol> found = copy_from_table(tk, 0))
            return add_symbol(*std::move(found));

        return add_symbol(Symbol::create_address(std::move(tk), offset_index++));
    }

    // 表达式中间结果：生成一个真正独立的临时变量（t0、t1、...）。
    // 不能直接用运算符 token 当结果名：一来 "+" 不是合法的变量名，二来
    // 第二个 "+" 会命中 copy_from_table 复用成同一个符号，多个临时变量互相别名。
    Symbol create_temp(){
        Token tk(TokenType::Variable, "t" + std::to_string(temp_index++));
        return add_symbol(Symbol::create_address(std::move(tk), offset_index++));
    }

    Symbol create_label(Token tk){
        return add_symbol(Symbol::create_label(std::move(tk)));
    }

    int local_size() const {
        return offset_index;
    }

    // 只读窥视已登记的符号（调试 / 测试 / 后续代码生成用）。
    [[nodiscard]] const std::vector<Symbol>& symbols_view() const noexcept {
        return symbols;
    }
};

class StaticSymbolTable{
    // key 自己持有一份名字：若存 string_view，指向的是被 move 进容器的 Symbol
    // 内部那块内存，SSO 字符串一搬就悬空。
    std::unordered_map<std::string, Symbol> symbols;
    public:

        bool add(Symbol symbol){
            std::string key = symbol._tk.value;
            auto [it, inserted] = symbols.try_emplace(std::move(key), std::move(symbol));
            return inserted;
        }
};
}
