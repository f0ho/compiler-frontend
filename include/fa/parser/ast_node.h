#pragma once

#include<cstddef>
#include<memory>
#include<ostream>
#include<span>
#include<sstream>
#include<stdexcept>
#include<string>
#include<string_view>
#include<utility>
#include<vector>

#include "fa/lexer/token.h"

namespace fa {

// AST 节点种类。命名与 token.h 的 to_string 风格对齐（PascalCase），
// 且与节点类名一一对应，方便以后写 visitor / codegen 时按类型分派。
enum class ASTNodeType {
    KBlock,
    KBinaryExpr, // 1 + 1
    KUnaryExpr,  // ++i
    KVariable,
    KScalar,
    KIfStmt,
    KWhileStmt,
    KForStmt,
    KAssignStmt,
    KFunctionDeclareStmt,
    KDeclareStmt,
    KProgram,
    KFunctionArgs,
    KReturnStmt,
    KCallStmt,
    KType,
    KBreakStmt,
    KContinueStmt
};

// 节点种类的唯一文本来源：调试输出与测试断言都走这里，
[[nodiscard]] constexpr std::string_view to_string(ASTNodeType type) {
    switch (type) {
        case ASTNodeType::KBlock: return "block";
        case ASTNodeType::KBinaryExpr: return "binary_expr";
        case ASTNodeType::KUnaryExpr: return "unary_expr";
        case ASTNodeType::KVariable: return "variable";
        case ASTNodeType::KScalar: return "scalar";
        case ASTNodeType::KIfStmt: return "if";
        case ASTNodeType::KWhileStmt: return "while";
        case ASTNodeType::KForStmt: return "for";
        case ASTNodeType::KAssignStmt: return "assign";
        case ASTNodeType::KFunctionDeclareStmt: return "fn";
        case ASTNodeType::KDeclareStmt: return "declare";
        case ASTNodeType::KProgram: return "program";
        case ASTNodeType::KReturnStmt: return "return";
        case ASTNodeType::KCallStmt: return "call";
        case ASTNodeType::KType: return "type";
        case ASTNodeType::KFunctionArgs: return "args";
        case ASTNodeType::KBreakStmt: return "break";
        case ASTNodeType::KContinueStmt: return "continue";
    }
    return "unknown";
}

inline std::ostream& operator<<(std::ostream& os, ASTNodeType type) {
    os << to_string(type);
    return os;
}

// AST 节点：父节点通过 unique_ptr 独占 child，parent 是裸反向指针。
class ASTNode {
public:
    virtual ~ASTNode() = default;

    ASTNode(Token tk, ASTNodeType type) : _tk(tk), _type(type) {}

    void add_child(std::unique_ptr<ASTNode> node) {
        if (!node) throw std::invalid_argument("ASTNode::add_child: node must not be null");
        node->_parent = this;
        _children.push_back(std::move(node));
    }

    std::unique_ptr<ASTNode> take_child(std::size_t index) {
        _children.at(index);  // 越界时抛 std::out_of_range
        std::unique_ptr<ASTNode> node = std::move(_children[index]);
        _children.erase(_children.begin() + static_cast<std::ptrdiff_t>(index));
        node->_parent = nullptr;
        return node;
    }

    [[nodiscard]] const ASTNode* child(std::size_t index) const { return _children.at(index).get(); }
    [[nodiscard]] ASTNode* child(std::size_t index) { return _children.at(index).get(); }
    [[nodiscard]] std::size_t child_count() const noexcept { return _children.size(); }
    [[nodiscard]] std::span<const std::unique_ptr<ASTNode>> children() const noexcept { return _children; }
    [[nodiscard]] bool is_leaf() const noexcept { return _children.empty(); }

    [[nodiscard]] const Token& token() const noexcept { return _tk; }
    [[nodiscard]] ASTNodeType type() const noexcept { return _type; }

    [[nodiscard]] const ASTNode* parent() const noexcept { return _parent; }
    [[nodiscard]] ASTNode* parent() noexcept { return _parent; }

private:
    Token _tk;
    ASTNodeType _type;
    std::vector<std::unique_ptr<ASTNode>> _children;
    ASTNode* _parent = nullptr;
};

class Factor : public ASTNode {
public:
    Factor(Token tk, ASTNodeType type) : ASTNode(tk, type) {}
};

class Stmt : public ASTNode {
public:
    Stmt(Token tk, ASTNodeType type) : ASTNode(tk, type) {}
};

class Expr : public ASTNode {
public:
    Expr(Token tk, ASTNodeType type) : ASTNode(tk, type) {}
};

class Scalar : public Factor {
public:
    explicit Scalar(Token tk) : Factor(tk, ASTNodeType::KScalar) {}
};

class Variable : public Factor {
public:
    explicit Variable(Token tk) : Factor(tk, ASTNodeType::KVariable) {}
};

class Block : public Stmt {
public:
    explicit Block(Token tk) : Stmt(tk, ASTNodeType::KBlock) {}

protected:
    Block(Token tk, ASTNodeType type) : Stmt(tk, type) {}
};

class IfStmt : public Stmt {
public:
    explicit IfStmt(Token tk) : Stmt(tk, ASTNodeType::KIfStmt) {}
};

class AssignStmt : public Stmt {
public:
    explicit AssignStmt(Token tk) : Stmt(tk, ASTNodeType::KAssignStmt) {}
};

class DeclareStmt : public Stmt {
public:
    explicit DeclareStmt(Token tk) : Stmt(tk, ASTNodeType::KDeclareStmt) {}
};

class ForStmt : public Stmt {
public:
    explicit ForStmt(Token tk) : Stmt(tk, ASTNodeType::KForStmt) {}
};

class FunctionDeclareStmt : public Stmt {
public:
    explicit FunctionDeclareStmt(Token tk)
        : Stmt(tk, ASTNodeType::KFunctionDeclareStmt) {}
};

class Program : public Block {
public:
    explicit Program(Token tk) : Block(tk, ASTNodeType::KProgram) {}
};

class FunctionArgs : public ASTNode {
public:
    explicit FunctionArgs(Token tk) : ASTNode(tk, ASTNodeType::KFunctionArgs) {}
};

// 类型名节点（int / bool / float / string）。
class Type : public ASTNode {
public:
    explicit Type(Token tk) : ASTNode(tk, ASTNodeType::KType) {}
};

class ReturnStmt : public Stmt {
    public:
        explicit ReturnStmt(Token tk) : Stmt(tk, ASTNodeType::KReturnStmt){}
};


class CallStmt : public Stmt {
    public:
        explicit CallStmt(Token tk) : Stmt(tk, ASTNodeType::KCallStmt){}
};

class WhileStmt : public Stmt {
    public:
        explicit WhileStmt(Token tk) : Stmt(tk, ASTNodeType::KWhileStmt){}
};

class BreakStmt : public Stmt {
    public:
        explicit BreakStmt(Token tk) : Stmt(tk, ASTNodeType::KBreakStmt){}
};


class ContinueStmt : public Stmt {
    public:
        explicit ContinueStmt(Token tk) : Stmt(tk, ASTNodeType::KContinueStmt){}
};


namespace ast_detail{

// 节点本身是否值得打印 token.value：
// 变量/字面量/类型/运算符这类带信息量的 token 打印，
// 而 program/block/if 的锚点 token（'{'、'if' 等）属于结构噪声，不打印。
[[nodiscard]] constexpr bool has_value(ASTNodeType type) noexcept{
    switch(type){
        case ASTNodeType::KVariable:
        case ASTNodeType::KScalar:
        case ASTNodeType::KType:
        case ASTNodeType::KBinaryExpr:
        case ASTNodeType::KUnaryExpr:
        case ASTNodeType::KAssignStmt:
        case ASTNodeType::KCallStmt:
            return true;
        default:
            return false;
    }
}

inline void dump(std::ostream& os, const ASTNode& node, std::size_t depth){
    os << std::string(depth * 2, ' ') << node.type();
    if(has_value(node.type()) && !node.token().value.empty()){
        os << ' ' << node.token().value;
    }
    os << '\n';
    for(const std::unique_ptr<ASTNode>& child : node.children()){
        dump(os, *child, depth + 1);
    }
}

}  // namespace ast_detail

// 把整棵 AST 打成缩进树（2 空格一层），便于调试与测试断言。
[[nodiscard]] inline std::string to_string(const ASTNode& node){
    std::ostringstream os;
    ast_detail::dump(os, node, 0);
    return os.str();
}

inline std::ostream& operator<<(std::ostream& os, const ASTNode& node){
    ast_detail::dump(os, node, 0);
    return os;
}
} // namespace fa
