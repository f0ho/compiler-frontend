#pragma once

namespace fa{
enum class ASTNodeType{
    KBlock,
    KBinary_Expr, // 1 + 1
    KUnary_Expr, // ++i
    KValable,
    KScalar,
    KIf_Stmt,
    KWhile_Stmt,
    KFor_Stmt,
    KAssign_Stmt,
    KFunction_Declare_Stmt,
    KDeclare_Stmt
};
}
