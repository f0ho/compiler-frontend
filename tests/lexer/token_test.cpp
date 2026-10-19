#include<catch2/catch_test_macros.hpp>
#include "fa/lexer/token.h"
#include<iostream>

TEST_CASE("test token operator << override"){
    Token tk = Token(TokenType::Keyword, "if");
    std::cout << tk << std::endl; 
}
