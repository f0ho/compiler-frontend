#include "fa/lexer/lexer_input.h"

#include<cstddef>
#include<string>

#include<fmt/format.h>

#include "fa/lexer/lexical_exception.h"

namespace fa{

LexerInput::LexerInput(std::span<const char> source) : _cursor(source){}

bool LexerInput::has(std::size_t n) const{
    return _cursor.has(n);
}

char LexerInput::peek(std::size_t n) const{
    if (!has(n)){
        throw LexicalException(
            fmt::format("peek({}) is out of range: only {} character(s) remain", n, rest().size()), location());
    }
    return _cursor.peek(n);
}

char LexerInput::next(){
    if (!has()) throw LexicalException("cannot advance: already at end of input", location());

    const char c = _cursor.next();
    if (c == '\n'){
        ++_line;
        _column = 1;
    } else {
        ++_column;
    }
    return c;
}

void LexerInput::skip_trivia(){
    while (has()){
        const char c = peek();
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r'){
            next();
            continue;
        }
        if (c != '/' || !has(1)) break;

        if (peek(1) == '/'){
            // 行注释：吃到换行为止（换行留给下一轮跳过）
            next();
            next();
            while (has() && peek() != '\n') next();
            continue;
        }

        if (peek(1) == '*'){
            // 块注释：吃到 "*/" 为止，允许跳行
            const SourceLocation begin = location();
            next();
            next();

            bool closed = false;
            while (has()){
                if (peek() == '*' && has(1) && peek(1) == '/'){
                    next();
                    next();
                    closed = true;
                    break;
                }
                next();
            }
            if (!closed) throw LexicalException("unterminated block comment", begin);
            continue;
        }

        break;
    }
}

SourceLocation LexerInput::location() const{
    return SourceLocation{.offset = _cursor.position(), .line = _line, .column = _column};
}

std::size_t LexerInput::position() const{
    return _cursor.position();
}

const char* LexerInput::ptr() const{
    return _cursor.ptr();
}

std::span<const char> LexerInput::rest() const{
    return _cursor.rest();
}
}
