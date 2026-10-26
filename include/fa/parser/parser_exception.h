#pragma once
#include<stdexcept>
#include<string>


namespace fa{

class ParserException : public std::runtime_error{
public:

    explicit ParserException(std::string message)
        : std::runtime_error(message), _message(std::move(message)) {}

    const std::string& message() const noexcept { return _message; }

private:
    std::string _message;
};
}
