#include "fa/lexer/peek_iterator.h"

#include "fa/lexer/lexical_exception.h"

namespace fa{

PeekIterator::PeekIterator(std::span<const char> source) : _cursor(source){}

bool PeekIterator::has(std::size_t n) const{
    return _cursor.has(n);
}

char PeekIterator::peek(std::size_t n) const{
    return _cursor.peek(n);
}

char PeekIterator::next(){
    const char c = _cursor.next();
    if (c == '\n'){
        ++_line;
        _column = 1;
    } else {
        ++_column;
    }
    return c;
}

PeekIterator::Checkpoint PeekIterator::checkpoint() const{
    return Checkpoint{_cursor.position(), _line, _column};
}

void PeekIterator::restore(Checkpoint checkpoint){
    _cursor.seek(checkpoint.position);
    _line = checkpoint.line;
    _column = checkpoint.column;
}

void PeekIterator::skip_trivia(){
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

SourceLocation PeekIterator::location() const{
    return SourceLocation{.offset = _cursor.position(), .line = _line, .column = _column};
}

std::size_t PeekIterator::position() const{
    return _cursor.position();
}

const char* PeekIterator::ptr() const{
    return _cursor.ptr();
}

std::span<const char> PeekIterator::rest() const{
    return _cursor.rest();
}
}
