#pragma once

#include<stdexcept>
#include<fmt/format.h>

namespace fa{
class LexicalException : public std::runtime_error{
public:
    explicit LexicalException(const char& c) : std::runtime_error(fmt::format("unexcept character {}", c)){}
};
}
