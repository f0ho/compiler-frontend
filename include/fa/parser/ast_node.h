#pragma once

#include<vector>
#include<memory>
#include<string_view>

#include "fa/lexer/token.h"
#include "fa/parser/ast_node_types.h"

namespace fa{

class ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> children;
    ASTNode* parent = nullptr;
    Token _tk;
    std::string_view _lable;
    ASTNodeType _type;

    explicit ASTNode(Token tk) :_tk(tk), _lable(tk.value){}

    explicit ASTNode(Token tk, std::string_view lable, ASTNodeType type) : _tk(tk), _lable(lable), _type(type) {}

    void add_child(std::unique_ptr<ASTNode> node){
        node->parent = this;
        children.push_back(std::move(node));
    }

    auto get_child(int index) {
        return std::move(children[index]);
    }

};


class Factor : public ASTNode{
    public:
        explicit Factor(Token tk, std::string_view lable, ASTNodeType type) : ASTNode(tk, lable,type){}
};


class Stmt : public ASTNode{
public:
    explicit Stmt(Token tk, std::string_view lable, ASTNodeType type): ASTNode(tk, lable, type){}
};


class Expr : public ASTNode{
    public:
        explicit Expr(Token tk) : ASTNode(tk){}

};


class Scalar : public Factor{
    public:
        explicit Scalar(Token tk) : Factor(tk, nullptr, ASTNodeType::KScalar){}
};


class Varible : public Factor{
    public:
        explicit Varible(Token tk) : Factor(tk, nullptr, ASTNodeType::KValable){}
};


class Block : public Stmt{
public:
    explicit Block(Token tk) : Stmt(tk, "block", ASTNodeType::KBlock){}

};


class IfStmt : public Stmt{
public:
    explicit IfStmt(Token tk) : Stmt(tk, "if", ASTNodeType::KIf_Stmt){}

};

class AssignStmt : public Stmt{
public:
    explicit AssignStmt(Token tk) : Stmt(tk, "assign", ASTNodeType::KAssign_Stmt){}


};

class DeclareStmt : public Stmt{
public:
    explicit DeclareStmt(Token tk) : Stmt(tk, "declare", ASTNodeType::KFunction_Declare_Stmt){}

};
class ForStmt : public Stmt{
public:
    explicit ForStmt(Token tk) : Stmt(tk, "for", ASTNodeType::KFor_Stmt){}
};
class FunctionDeclareStmt : public Stmt{
    public:
        explicit FunctionDeclareStmt(Token tk) : Stmt(tk, "fn", ASTNodeType::KFunction_Declare_Stmt) {}
};

class Progrem : public Block{
    public:
        explicit Progrem(Token tk) : Block(tk){}
};
}
