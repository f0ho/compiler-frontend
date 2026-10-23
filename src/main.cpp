#include "fa/lexer/lexer.h"
#include<vector>
#include<iostream>

int main(){
    fa::Lexer l(fa::Source("123 + 123 - 100 if (a == 3) hello else \"123\""));
    std::vector<fa::Token> tks = l.tokenize();
    for (auto tk : tks){
        std::cout << tk << std::endl;
    }
}

