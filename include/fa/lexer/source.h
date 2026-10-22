#pragma once
#include<string>
#include<string_view>
#include<utility>

namespace fa{

struct Source{
    std::string text;

    explicit Source(std::string _text) : text(std::move(_text)){}

    [[nodiscard]] std::string_view view() const { return text; }
};
}
