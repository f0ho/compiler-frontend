#pragma once

#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include "fa/lexer/token.h"

namespace fa {

enum class ASTNodeType {
    KBlock,
    KBinary_Expr, // 1 + 1
    KUnary_Expr,  // ++i
    KValable,
    KScalar,
    KIf_Stmt,
    KWhile_Stmt,
    KFor_Stmt,
    KAssign_Stmt,
    KFunction_Declare_Stmt,
    KDeclare_Stmt
};

class ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> children;
    ASTNode* parent = nullptr;
    Token _tk;
    std::string_view _lable;
    ASTNodeType _type;

    explicit ASTNode(Token tk) : _tk(std::move(tk)), _lable(_tk.value) {}

    ASTNode(Token tk, std::string_view lable, ASTNodeType type)
        : _tk(std::move(tk)), _lable(lable), _type(type) {}

    virtual ~ASTNode() = default;

    void add_child(std::unique_ptr<ASTNode> node) {
        if (node) {
            node->parent = this;
        }
        children.push_back(std::move(node));
    }

    std::unique_ptr<ASTNode> get_child(int index) { return std::move(children[index]); }
};

class Factor : public ASTNode {
public:
    Factor(Token tk, std::string_view lable, ASTNodeType type)
        : ASTNode(std::move(tk), lable, type) {}
};

class Stmt : public ASTNode {
public:
    Stmt(Token tk, std::string_view lable, ASTNodeType type)
        : ASTNode(std::move(tk), lable, type) {}
};

class Expr : public ASTNode {
public:
    explicit Expr(Token tk) : ASTNode(std::move(tk)) {}
};

class Scalar : public Factor {
public:
    explicit Scalar(Token tk) : Factor(std::move(tk), std::string_view{}, ASTNodeType::KScalar) {}
};

class Varible : public Factor {
public:
    explicit Varible(Token tk)
        : Factor(std::move(tk), std::string_view{}, ASTNodeType::KValable) {}
};

class Block : public Stmt {
public:
    explicit Block(Token tk) : Stmt(std::move(tk), "block", ASTNodeType::KBlock) {}
};

class IfStmt : public Stmt {
public:
    explicit IfStmt(Token tk) : Stmt(std::move(tk), "if", ASTNodeType::KIf_Stmt) {}
};

class AssignStmt : public Stmt {
public:
    explicit AssignStmt(Token tk) : Stmt(std::move(tk), "assign", ASTNodeType::KAssign_Stmt) {}
};

class DeclareStmt : public Stmt {
public:
    explicit DeclareStmt(Token tk)
        : Stmt(std::move(tk), "declare", ASTNodeType::KDeclare_Stmt) {}
};

class ForStmt : public Stmt {
public:
    explicit ForStmt(Token tk) : Stmt(std::move(tk), "for", ASTNodeType::KFor_Stmt) {}
};

class FunctionDeclareStmt : public Stmt {
public:
    explicit FunctionDeclareStmt(Token tk)
        : Stmt(std::move(tk), "fn", ASTNodeType::KFunction_Declare_Stmt) {}
};

class Progrem : public Block {
public:
    explicit Progrem(Token tk) : Block(std::move(tk)) {}
};

} // namespace fa
