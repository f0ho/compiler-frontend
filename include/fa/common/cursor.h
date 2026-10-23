#pragma once
#include<span>

namespace fa{
template<typename T>
class Cursor{
    std::span<const T> _s;
    std::size_t _i = 0;


public:
    explicit Cursor(std::span<const T> s): _s(s){}

    bool has(size_t n = 0) const{
        return _i + n < _s.size();
    }

    T next(){
        return _s[_i++];
    }

    T peek(std::size_t n = 0) const{
        return _s[_i + n];
    }

    void put_back(std::size_t n = 1){
        _i -= _i >= n ? n : 0;
    }

    const T* ptr() const{
       return _s.data() + _i;
    }



};
}
