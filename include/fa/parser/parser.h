#pragma once

#include<memory>
#include<span>
#include<string_view>
#include<vector>

#include "fa/parser/ast_node.h"
#include "fa/lexer/token.h"
#include "fa/parser/parser_exception.h"
#include "fa/parser/parser_input.h"
#include "fa/common/operator_table.h"


namespace fa{
class Parser{
public:
    explicit Parser(std::span<const Token> tokens);


    std::unique_ptr<ASTNode> program();

private:

    std::unique_ptr<ASTNode> expr(int k = kPrecLowest);

    std::unique_ptr<ASTNode> primary();

    std::unique_ptr<ASTNode> make_binary(Token op, std::unique_ptr<ASTNode> lhs, std::unique_ptr<ASTNode> rhs);

    std::unique_ptr<ASTNode> make_assign(Token op, std::unique_ptr<ASTNode> lhs, std::unique_ptr<ASTNode> rhs);

    std::unique_ptr<ASTNode> declare_stmt();

    std::unique_ptr<ASTNode> assign_stmt();

    std::unique_ptr<ASTNode> stmt();

    // 简单语句（var/赋值/return/调用）结尾统一要求 ';'。
    void expect_semi();

    std::unique_ptr<ASTNode> function_declare_stmt();

    std::unique_ptr<ASTNode> parse_type();

    std::unique_ptr<ASTNode> param_list();

    std::unique_ptr<ASTNode> call_args();

    std::unique_ptr<ASTNode> if_stmt();

    std::unique_ptr<ASTNode> tail();

    std::unique_ptr<ASTNode> block();

    std::unique_ptr<ASTNode> for_stmt();

    std::unique_ptr<ASTNode> return_stmt();

    std::unique_ptr<ASTNode> call_stmt();

    std::unique_ptr<ASTNode> while_stmt();

    std::unique_ptr<ASTNode> break_stmt();

    std::unique_ptr<ASTNode> continue_stmt();
    ParserInput _in;
};
}
