#pragma once
#include<cstddef>
#include<span>
#include<stdexcept>

namespace fa{
// 非拥有、连续内存上的随机访问游标。
// 只负责最基础的索引操作；行列号与 trivia 跳过见 LexerInput。
//
// 所有访问都不会越界：has() 只查询，peek()/next() 越界时抛 std::out_of_range。
template<typename T>
class Cursor{
    std::span<const T> _s;
    std::size_t _i = 0;

public:
    explicit Cursor(std::span<const T> s): _s(s){}

    // 从当前位置起是否还剩至少 n+1 个元素。
    // 用减法而不是 _i + n，避免 n 很大时加法溢出导致误判。
    [[nodiscard]] bool has(std::size_t n = 0) const{
        return _i <= _s.size() && n < _s.size() - _i;
    }

    // 消费并返回当前元素；已到末尾时抛出 std::out_of_range。
    T next(){
        if (!has()) throw std::out_of_range("Cursor::next: no more elements");
        return _s[_i++];
    }

    // 返回当前位置之后的第 n 个元素；越界时抛出 std::out_of_range。
    [[nodiscard]] const T& peek(std::size_t n = 0) const{
        if (!has(n)) throw std::out_of_range("Cursor::peek: index out of range");
        return _s[_i + n];
    }

    // 回退 n 个元素；最多退到开头。不处理行列号（Cursor 不跟踪行列）。
    void put_back(std::size_t n = 1){
        _i = n >= _i ? 0 : _i - n;
    }

    [[nodiscard]] std::size_t position() const{
        return _i;
    }

    [[nodiscard]] const T* ptr() const{
        // _i <= size 由 next()/peek()/put_back() 的检查保证。
        // 单独处理 _i == 0，避免空 span 上对 nullptr 做指针加法。
        return _i == 0 ? _s.data() : _s.data() + _i;
    }

    [[nodiscard]] std::span<const T> rest() const{
        // _i <= size 由 next()/peek()/put_back() 的检查保证。
        return _s.subspan(_i);
    }
};
}
