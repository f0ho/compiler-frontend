#pragma once
#include<iterator>
#include<deque>
namespace fa {


template<typename T>
struct PeekIterator{

    using Value = typename std::iterator_traits<T>::value_type;

    T _it, _end;
    const int Size = 10;
    std::deque<Value> _buf;
    std::deque<Value> stk;

    PeekIterator(T begin, T end ) : _it(begin), _end(end) {}

    void fill(size_t n){
        while(_buf.size() <= n && _it != _end){
            _buf.push_back(*_it++);
        }
    }

    const Value& peek(size_t n = 0){
        fill(n);
        return _buf[n];
    }

    Value next(){
        fill(0);
        Value v = std::move(_buf[0]);
        _buf.pop_front();
        if (stk.size() >= Size) stk.pop_front();
        stk.push_back(v);
        return v;
    }

    void put_back(){
        if (!stk.empty()){
            Value v = stk.back();
            stk.pop_back();
            _buf.push_front(v);
        }
    }

    bool has(size_t n = 0){
        fill(n);
        return !_buf.empty() || _it != _end;
    }

};
}
