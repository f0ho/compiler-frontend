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

void Translator::translate_assign_stmt(const ASTNode& node) {
    Symbol symbol = _table.create_symbol(node.child(0)->token());

    Symbol addr = translate_expr(*node.child(1));
    _program.add(TacInstruction{addr, std::nullopt, "=", TacInstructionType::KAssign, symbol});

}

void Translator::translate_declare_stmt(const ASTNode& node) {
    // TODO: 申请栈偏移，符号入 _table
    if(_table.exists(node.child(0)->token())){
        throw std::logic_error(std::string("declared!!"));
    }

    Symbol symbol = _table.create_symbol(node.child(0)->token());
    Symbol addr = translate_expr(*node.child(1));
    _program.add(TacInstruction{addr, std::nullopt, "=", TacInstructionType::KAssign, symbol});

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
            return _table.create_label(node.token());
        case ASTNodeType::KVariable:
            return _table.create_symbol(node.token());
        case ASTNodeType::KBinaryExpr: {
            // 先翻译两个子表达式（子树的值先算出来），再给本节点发一条三地址码。
            Symbol lhs = translate_expr(*node.child(0));
            Symbol rhs = translate_expr(*node.child(1));
            Symbol n = _table.create_temp();

            _program.add(TacInstruction{lhs, rhs, node.token().value,
                                        TacInstructionType::KAssign, n});
            return n;
        }
        case ASTNodeType::KUnaryExpr: {
            // 一元表达式只有 child(0)，没有右操作数。
            Symbol operand = translate_expr(*node.child(0));
            Symbol n = _table.create_temp();

            _program.add(TacInstruction{std::nullopt, operand, node.token().value,
                                        TacInstructionType::KAssign, n});
            return n;
        }
        default:
            throw std::logic_error(std::string("Translator::translate_expr: unexpected node ") +
                                   std::string(to_string(node.type())));
    }
}

}  // namespace fa
