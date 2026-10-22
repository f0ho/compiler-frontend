#pragma once
#include<stdexcept>
#include<string>
#include<utility>
#include<fmt/format.h>

#include "fa/lexer/source_location.h"

namespace fa{

class LexicalException : public std::runtime_error{
public:
    LexicalException(std::string message, SourceLocation where)
        : std::runtime_error(fmt::format("{} at {} (offset {})", message, where.to_string(), where.offset)),
          _message(std::move(message)),
          _where(where) {}

    // 不带位置信息，仅供内部构造（例如拿不到源码位置时）。
    explicit LexicalException(std::string message)
        : std::runtime_error(message), _message(std::move(message)) {}

    const std::string& message() const noexcept { return _message; }
    const SourceLocation& where() const noexcept { return _where; }

private:
    std::string _message;
    SourceLocation _where;
};
}
