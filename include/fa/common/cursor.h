#pragma once
#include<cstddef>
#include<span>

namespace fa{
// 非拥有、连续内存上的随机访问游标。
// 只负责最基础的索引操作；更安全的 peek/checkpoint 语义见 PeekIterator。
template<typename T>
class Cursor{
    std::span<const T> _s;
    std::size_t _i = 0;

public:
    explicit Cursor(std::span<const T> s): _s(s){}

    [[nodiscard]] bool has(std::size_t n = 0) const{
        return _i < _s.size() && n < _s.size() - _i;
    }

    T next(){
        return _s[_i++];
    }

    // 调用前必须确认 has(n)。
    [[nodiscard]] const T& peek(std::size_t n = 0) const{
        return _s[_i + n];
    }

    void put_back(std::size_t n = 1){
        _i = n >= _i ? 0 : _i - n;
    }

    [[nodiscard]] std::size_t position() const{
        return _i;
    }

    void seek(std::size_t position){
        _i = position < _s.size() ? position : _s.size();
    }

    [[nodiscard]] const T* ptr() const{
        return _s.data() + _i;
    }

    [[nodiscard]] std::span<const T> rest() const{
        return _s.subspan(_i);
    }
};
}
