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
    KDeclare_Stmt,
    KProgram
};

class ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> children;
    ASTNode* parent = nullptr;
    Token _tk;
    std::string_view _lable;
    ASTNodeType _type;

    explicit ASTNode(Token tk) : _tk(tk), _lable(_tk.value) {}

    ASTNode(Token tk, std::string_view lable, ASTNodeType type)
        : _tk(tk), _lable(lable), _type(type) {}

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
        : ASTNode(tk, lable, type) {}
};

class Stmt : public ASTNode {
public:
    Stmt(Token tk, std::string_view lable, ASTNodeType type)
        : ASTNode(tk, lable, type) {}
};

class Expr : public ASTNode {
public:
    explicit Expr(Token tk) : ASTNode(tk) {}
    explicit Expr(Token tk, ASTNodeType type) : ASTNode(tk, tk.value, type){}
 };

class Scalar : public Factor {
public:
    explicit Scalar(Token tk) : Factor(tk, std::string_view{}, ASTNodeType::KScalar) {}
};

class Varible : public Factor {
public:
    explicit Varible(Token tk)
        : Factor(tk, std::string_view{}, ASTNodeType::KValable) {}
};

class Block : public Stmt {
public:
    explicit Block(Token tk) : Stmt(tk, "block", ASTNodeType::KBlock) {}

protected:
    Block(Token tk, std::string_view lable, ASTNodeType type)
        : Stmt(tk, lable, type) {}
};

class IfStmt : public Stmt {
public:
    explicit IfStmt(Token tk) : Stmt(tk, "if", ASTNodeType::KIf_Stmt) {}
};

class AssignStmt : public Stmt {
public:
    explicit AssignStmt(Token tk) : Stmt(tk, "assign", ASTNodeType::KAssign_Stmt) {}
};

class DeclareStmt : public Stmt {
public:
    explicit DeclareStmt(Token tk)
        : Stmt(tk, "declare", ASTNodeType::KDeclare_Stmt) {}
};

class ForStmt : public Stmt {
public:
    explicit ForStmt(Token tk) : Stmt(tk, "for", ASTNodeType::KFor_Stmt) {}
};

class FunctionDeclareStmt : public Stmt {
public:
    explicit FunctionDeclareStmt(Token tk)
        : Stmt(tk, "fn", ASTNodeType::KFunction_Declare_Stmt) {}
};

class Program : public Block {
public:
    explicit Program(Token tk) : Block(tk, "program", ASTNodeType::KProgram) {}
};

} // namespace fa
