#pragma once

#include "fa/parser/ast_node.h"
#include "fa/common/cursor.h"

namespace fa{
class Parser{
public:
    Parser(){

    }

private:

    //Expr
    // E(k) = E(k + 1) E_(k)
    // E_(k) = op(k) E(k + 1) E_(k) | null
    ASTNode E(int k);

    ASTNode E_(int k);

    ASTNode combie();

    ASTNode race();
};
}
