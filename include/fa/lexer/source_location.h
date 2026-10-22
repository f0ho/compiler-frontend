#pragma once
#include<cstddef>
#include<string>

namespace fa{

// 源文件中的一个位置。offset 是 0-based 字节偏移，line / column 是 1-based。
struct SourceLocation{
    std::size_t offset = 0;
    std::size_t line = 1;
    std::size_t column = 1;

    std::string to_string() const {
        return std::to_string(line) + ":" + std::to_string(column);
    }
};
}
