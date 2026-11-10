#pragma once

#include<vector>
#include<memory>
#include<unordered_map>

#include<fa/lexer/token.h>

namespace fa{

enum class SymbolType{
    KAddress_symbol,
    KImmediate_symbol,
    KLabel_symbol,
    KNone_symbol
};

class SymbolTable;

class Symbol{

    public:
    Token _tk;
    SymbolType _type;
    int offset = 0;
    int layer_offerset = 0;

    SymbolTable* parent = nullptr;

    Symbol(SymbolType type): _type(type){}

    SymbolType type() const { return _type; }
    SymbolTable* owner() const { return parent; }

    Symbol copy(){
        Symbol symbol(this->_type);
        symbol._tk = this->_tk;
        symbol.parent = this->parent;
        return symbol;
    }

    bool is_null(){
        return _type == SymbolType::KNone_symbol;
    }

    static Symbol create_label(Token tk){
        Symbol symbol(SymbolType::KLabel_symbol);
        symbol._tk = tk;
        return symbol;
    }

    static Symbol create_address(Token tk){
        Symbol symbol(SymbolType::KAddress_symbol);
        symbol._tk = tk;
        return symbol;

    }

    static Symbol create_immediate(Token tk){
        Symbol symbol(SymbolType::KImmediate_symbol);
        symbol._tk = tk;
        return symbol;
    }

    static Symbol create_none(){
        Symbol symbol(SymbolType::KNone_symbol);
        return symbol;
    }

};

class SymbolTable{

    std::vector<std::unique_ptr<SymbolTable>> children;
    std::vector<Symbol> symbols;
    int tmp_index = 0;
    int offerset_index = 0;
    int level = 0;

    Symbol copy_from_table(Token tk, int layer_offerset){
        for(auto& symbol : symbols){
            if(symbol._tk == tk) {
                Symbol s = symbol.copy();
                symbol.layer_offerset = layer_offerset;
                return s;
            }
        }
        if(parent) return parent->copy_from_table(tk, layer_offerset + 1);
        return Symbol::create_none();
     }

    public:
    SymbolTable* parent = nullptr;

    void add_symbol(Symbol symbol){
        symbol.parent = this;
        symbols.push_back(std::move(symbol));
    }

    void add_child(std::unique_ptr<SymbolTable> child){
        child->parent = this;
        child->level = level + 1;
        children.push_back(std::move(child));

    }

    bool exists(Token tk){
        for(const auto& symbol : symbols) if(symbol._tk == tk) return true;
        if(parent) return parent->exists(tk);

        return false;
    }

    void create_symbol(Token tk){
        Symbol symbol = Symbol::create_none();
        if(tk.is_scalar()){
            symbol = Symbol::create_immediate(tk);
        }else{
            symbol = copy_from_table(tk, 0);
            if(symbol.is_null()) symbol = Symbol::create_address(tk);
        }

        add_symbol(symbol);

    }

    void create_label(Token tk){
        add_symbol(Symbol::create_label(tk));
    }

    int local_size(){
        return offerset_index;
    }
};

class StaticSymbolTable{
    std::unordered_map<std::string_view, Symbol> symbols;
    public:

        bool add(Symbol symbol){
            auto [it, inserted] = symbols.try_emplace(std::string(symbol._tk.value), std::move(symbol));
            return inserted;
        }
};
}
