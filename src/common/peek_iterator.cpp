#include<string>

template <typename T>
struct PeekIterator{
    int index;
    T _source;
    PeekIterator(T source) : _source(source){

    }
};
