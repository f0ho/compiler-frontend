#include <fa/translator/translator.h>

#include <stdexcept>
#include <string>

namespace fa {

void Translator::translate(const ASTNode& program_node) {
    for (const auto& child : program_node.children()) {
        if (child) translate_stmt(*child);
    }
}

void Translator::translate_stmt(const ASTNode& node) {
    switch (node.type()) {
        case ASTNodeType::KAssignStmt:
            translate_assign_stmt(node);
            break;
        case ASTNodeType::KDeclareStmt:
            translate_declare_stmt(node);
            break;
        case ASTNodeType::KIfStmt:
            translate_if_stmt(node);
            break;
        case ASTNodeType::KForStmt:
            translate_for_stmt(node);
            break;
        case ASTNodeType::KWhileStmt:
            translate_while_stmt(node);
            break;
        case ASTNodeType::KBlock:
        case ASTNodeType::KProgram:
            translate(node);
            break;
        default:
            break;
    }
}

void Translator::translate_assign_stmt(const ASTNode& /*node*/) {
    // TODO: lhs = node.child(0)->token() 查表，rhs = translate_expr(*node.child(1))
}

void Translator::translate_declare_stmt(const ASTNode& /*node*/) {
    // TODO: 申请栈偏移，符号入 _table
}

void Translator::translate_if_stmt(const ASTNode& /*node*/) {
    // TODO: 生成 label / goto，再递归翻译 then / else 块
}

void Translator::translate_for_stmt(const ASTNode& /*node*/) {
    // TODO: 展开成 init; loop: if cond -> body -> step -> goto loop
}

void Translator::translate_while_stmt(const ASTNode& /*node*/) {
    // TODO: 同上，没有 init/step
}

Symbol Translator::translate_expr(const ASTNode& node) {
    switch (node.type()) {
        case ASTNodeType::KScalar:
            return Symbol::create_immediate(node.token());
        case ASTNodeType::KVariable:
            return Symbol::create_address(node.token());
        case ASTNodeType::KBinaryExpr:
        case ASTNodeType::KUnaryExpr:
            // TODO: 先 translate_expr 左右子，再 emit 一条临时变量的 KAssign
            throw std::logic_error("Translator::translate_expr: binary/unary expr not implemented yet");
        default:
            throw std::logic_error(std::string("Translator::translate_expr: unexpected node ") +
                                   std::string(to_string(node.type())));
    }
}

}  // namespace fa
