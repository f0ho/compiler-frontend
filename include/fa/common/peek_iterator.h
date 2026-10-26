#pragma once
#include<cstddef>
#include<span>

#include "fa/common/cursor.h"

namespace fa{

// 面向 Lexer/Parser 的“可窥视迭代器”。
//
// 它不缓存、不分配：底层仍是 Cursor<T> 的连续 span 索引。
// 这里只把索引操作包装成更明确的语义：
//   peek(n)      只看第 n 个元素，不前进（调用前需 has(n)）
//   next()       前进并返回当前元素（调用前需 has()）
//   checkpoint() 记录当前位置
//   restore()    回到某个 checkpoint，用于有限回溯
// 因为底层连续，ptr() / rest() 仍可直接切出 string_view。
template<typename T>
class PeekIterator{
public:
    struct Checkpoint{
        std::size_t position;
    };

    explicit PeekIterator(std::span<const T> source) : _cursor(source){}

    [[nodiscard]] bool has(std::size_t n = 0) const{
        return _cursor.has(n);
    }

    // 调用前必须确认 has(n)。
    [[nodiscard]] const T& peek(std::size_t n = 0) const{
        return _cursor.peek(n);
    }

    // 调用前必须确认 has()。
    T next(){
        return _cursor.next();
    }

    void put_back(std::size_t n = 1){
        _cursor.put_back(n);
    }

    [[nodiscard]] Checkpoint checkpoint() const{
        return Checkpoint{_cursor.position()};
    }

    void restore(Checkpoint checkpoint){
        _cursor.seek(checkpoint.position);
    }

    [[nodiscard]] std::size_t position() const{
        return _cursor.position();
    }

    [[nodiscard]] const T* ptr() const{
        return _cursor.ptr();
    }

    [[nodiscard]] std::span<const T> rest() const{
        return _cursor.rest();
    }

private:
    Cursor<T> _cursor;
};
}
