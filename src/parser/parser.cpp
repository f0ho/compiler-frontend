#include "fa/parser/parser.h"


namespace fa {

    Parser::Parser(std::span<const Token> tokens) : _in(tokens){}

    std::unique_ptr<ASTNode> Parser::primary(){
        Token tk = _in.peek();
        std::string_view value = tk.value;
        if(tk.type == TokenType::Bracket && value == "("){
            _in.next_match("(");
            auto inner = expr();
            _in.next_match(")");
            return inner;
        }else if(tk.type == TokenType::Operator && is_prefix_unary(value)){
            _in.next_match(value);
            auto node = primary();
            auto unary_expr = std::make_unique<ASTNode>(tk, tk.value, ASTNodeType::KUnary_Expr);
            unary_expr->add_child(std::move(node));
            return unary_expr;
        }

        if(tk.is_scalar()){
            _in.next();
            return std::make_unique<Scalar>(tk);
        }
        if(tk.is_valuable()){
            _in.next();
            return std::make_unique<Varible>(tk);
        }

        throw ParserException("...");
    }

    std::unique_ptr<ASTNode> Parser::make_binary(Token tk, std::unique_ptr<ASTNode> lhs, std::unique_ptr<ASTNode> rhs){
        auto node = std::make_unique<Expr>(tk, ASTNodeType::KBinary_Expr);
        node->add_child(std::move(lhs));
        node->add_child(std::move(rhs));
        return node;
    }

    std::unique_ptr<ASTNode> Parser::expr(int k){
        auto lhs = primary();

        while(_in.has()){
            Token tk = _in.peek();
            if(tk.type != TokenType::Operator) break;

            const std::int8_t prec = precedence(tk.value);
            if (prec < k) break;

            _in.next();

            //右结合
            const bool right_assoc = (prec == kPrecLowest);

            auto rhs = expr(right_assoc ? prec : prec + 1);
            lhs = make_binary(tk, std::move(lhs), std::move(rhs));

        }

       return lhs;
    }



}
