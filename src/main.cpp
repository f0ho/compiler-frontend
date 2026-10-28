#include "fa/lexer/lexer.h"
#include "fa/parser/parser.h"
#include<vector>
#include<iostream>

int main(){
    fa::Lexer l(fa::Source("fn       \n  add(int    \n  a, float b) float { while(i < 6){ print(\"123\"); break; continue; } return a + b; }"));

    std::vector<fa::Token> tokens = l.tokenize();

    try{
        fa::Parser p(tokens);
        auto node = p.program();
        std::cout << *node << std::endl;
    }catch(const fa::ParserException& e){
        std::cerr << "parse error: " << e.what() << std::endl;
        return 1;
    }
}
