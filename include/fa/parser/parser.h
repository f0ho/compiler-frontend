#pragma once

#include<memory>
#include<span>
#include<string_view>

#include "fa/parser/ast_node.h"
#include "fa/lexer/token.h"
#include "fa/parser/parser_exception.h"
#include "fa/parser/parser_input.h"
#include "fa/common/operator_table.h"


namespace fa{
class Parser{
public:
    explicit Parser(std::span<const Token> tokens);

private:

    std::unique_ptr<ASTNode> expr(int k = kPrecLowest);

    std::unique_ptr<ASTNode> primary();

    std::unique_ptr<ASTNode> make_binary(Token op, std::unique_ptr<ASTNode> lhs, std::unique_ptr<ASTNode> rhs);

    std::unique_ptr<ASTNode> factor();

    std::unique_ptr<ASTNode> declare_stmt();

    std::unique_ptr<ASTNode> assign_stmt();

    std::unique_ptr<ASTNode> stmt();

    std::unique_ptr<ASTNode> function_declare_stmt();

    std::unique_ptr<ASTNode> if_stmt();

    std::unique_ptr<ASTNode> tail();

    std::unique_ptr<ASTNode> block();

    std::unique_ptr<ASTNode> for_stmt();

    std::unique_ptr<ASTNode> program();
    ParserInput _in;
};
}
