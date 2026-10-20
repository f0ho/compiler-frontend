#pragma once

#include<stdexcept>
#include<format>

namespace fa{
class LexicalException : public std::runtime_error{
public:
    explicit LexicalException(const char& c) : std::runtime_error(std::format("unexcept character {}", c)){}
};
}
