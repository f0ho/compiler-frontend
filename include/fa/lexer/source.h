#pragma once
#include<string>
#include<string_view>

namespace fa{
struct Source{
    std::string _text;
    explicit Source(std::string text) : _text(std::move(text)){}
    std::string_view view() const {return _text; }
};
}
