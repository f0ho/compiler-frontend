#include "fa/parser/parser.h"

#include<utility>

namespace fa {

    Parser::Parser(Cursor<Token> tk) : _it(std::move(tk)){

    }

    std::unique_ptr<ASTNode> Parser::expr(int){
        return nullptr;
    }

}
