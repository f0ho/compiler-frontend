#pragma once

#include "fa/parser/ast_node.h"
#include "fa/translator/symbol.h"
#include "fa/translator/tac_instruction.h"
#include "fa/translator/tac_program.h"

namespace fa{

class Translator{
    public:
        void translate(const ASTNode& program_node);

        const TacProgram& program() const noexcept { return _program; }
        const SymbolTable& table() const noexcept { return _table; }
    private:
        void translate_stmt(const ASTNode& node);

        void translate_assign_stmt(const ASTNode& node);
        void translate_declare_stmt(const ASTNode& node);
        void translate_if_stmt(const ASTNode& node);
        void translate_for_stmt(const ASTNode& node);
        void translate_while_stmt(const ASTNode& node);

        // 表达式一定会“算出”一个符号（临时变量 / 立即数 / 已有变量），
        // 所以返回 Symbol 而不是 TacInstruction。
        [[nodiscard]] Symbol translate_expr(const ASTNode& node);

        SymbolTable _table;
        TacProgram _program;
};
}
