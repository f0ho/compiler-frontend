#pragma once

#include<memory>

#include "fa/parser/ast_node.h"
#include "fa/common/cursor.h"

namespace fa{
class Parser{
public:
    explicit Parser(Cursor<Token> tk);

private:

    //Expr
    // E(k) = E(k + 1) E_(k)
    // E_(k) = op(k) E(k + 1) E_(k) | null
    std::unique_ptr<ASTNode> expr(int k);


    Cursor<Token> _it;
};
}
