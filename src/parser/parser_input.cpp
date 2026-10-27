#include "fa/parser/parser_input.h"

#include<cstddef>
#include<string_view>

#include<fmt/format.h>

#include "fa/parser/parser_exception.h"

namespace fa{

ParserInput::ParserInput(std::span<const Token> tokens) : _cursor(tokens){}

bool ParserInput::has(std::size_t n) const{
    return _cursor.has(n);
}

const Token& ParserInput::peek(std::size_t n) const{
    if (!has(n)){
        throw ParserException(
            fmt::format("peek({}) is out of range: only {} token(s) remain", n, rest().size()));
    }
    return _cursor.peek(n);
}

Token ParserInput::next(){
    if (!has()) throw ParserException("cannot advance: already at end of input");
    return _cursor.next();
}

Token ParserInput::next_match(TokenType type, std::string_view s){
    const std::size_t where = position();
    Token tk = next();
    if (tk.type != type || tk.value != s){
        throw ParserException(fmt::format(
            "expected \"{}\" but got \"{}\" at token {}", s, tk.value, where));
    }
    return tk;
}

void ParserInput::put_back(std::size_t n){
    _cursor.put_back(n);
}


std::size_t ParserInput::position() const{
    return _cursor.position();
}

const Token* ParserInput::ptr() const{
    return _cursor.ptr();
}

std::span<const Token> ParserInput::rest() const{
    return _cursor.rest();
}
}
