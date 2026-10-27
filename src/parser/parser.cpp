#include "fa/parser/parser.h"


namespace fa {

    Parser::Parser(std::span<const Token> tokens) : _in(tokens){}

    std::unique_ptr<ASTNode> Parser::primary(){
        Token tk = _in.peek();
        std::string_view value = tk.value;
        if(tk.type == TokenType::Bracket && value == "("){
            _in.next();
            auto inner = expr();
            _in.next_match(TokenType::Bracket ,")");
            return inner;
        }else if(tk.type == TokenType::Operator && is_prefix_unary(value)){
            _in.next();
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
            Token look_ahead = _in.peek();
            if(look_ahead.type == TokenType::Operator && (look_ahead.value == "++" || look_ahead.value == "--")){
                auto unary_expr = std::make_unique<ASTNode>(look_ahead, look_ahead.value, ASTNodeType::KUnary_Expr);
                auto node = std::make_unique<Varible>(tk);
                unary_expr->add_child(std::move(node));
                _in.next();
                return unary_expr;
            }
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

            auto rhs = expr(prec + 1);
            lhs = make_binary(tk, std::move(lhs), std::move(rhs));

        }

       return lhs;
    }

    std::unique_ptr<ASTNode> Parser::factor(){
        Token tk = _in.peek();
        if(tk.is_scalar()){
            _in.next();
            return std::make_unique<Scalar>(tk);
        }else if(tk.is_valuable()){
            _in.next();
            return std::make_unique<Varible>(tk);
        }
        throw ParserException("...");
    }

    std::unique_ptr<ASTNode> Parser::declare_stmt(){
        _in.next_match(TokenType::Keyword ,"var");
        auto l = factor();

        Token tk = _in.next_match(TokenType::Operator, "=");
        auto node = std::make_unique<DeclareStmt>(tk);

        auto r = expr();

        node->add_child(std::move(l));
        node->add_child(std::move(r));

        return node;
    }

    std::unique_ptr<ASTNode> Parser::assign_stmt(){
        auto l = factor();

        Token tk = _in.next_match(TokenType::Operator, "=");
        auto node = std::make_unique<AssignStmt>(tk);

        auto r = expr();

        node->add_child(std::move(l));
        node->add_child(std::move(r));

        return node;
    }

    std::unique_ptr<ASTNode> Parser::stmt(){
        Token tk = _in.peek();
        Token tk1 = _in.peek(1);

        if(tk.is_valuable() && tk1.type == TokenType::Operator && tk1.value == "="){
            return assign_stmt();
        }else if(tk.type == TokenType::Keyword && tk.value == "var"){
            return declare_stmt();
        }
        throw ParserException("...");
    }

    std::unique_ptr<ASTNode> Parser::block(){
        Token tk = _in.next_match(TokenType::Bracket, "{");
        auto node = std::make_unique<Block>(tk);
        while(_in.has()){
            Token tmp = _in.peek();
            if(tmp.type == TokenType::Bracket && tmp.value == "}"){
                _in.next();
                break;
            }

            node->add_child(stmt());
        }
        return node;
    }

    std::unique_ptr<ASTNode> Parser::program(){
        // 顶层不加 {}：用第一个 token（空程序就是 End）作为 Program 节点的锚点，不消耗。
        Token tk = _in.has() ? _in.peek() : Token(TokenType::End, std::string_view{});
        auto node = std::make_unique<Program>(tk);

        while(_in.has() && _in.peek().type != TokenType::End){
            node->add_child(stmt());
        }
        if(_in.has()) _in.next();  // 吃掉 End 哨兵

        return node;
    }

    std::unique_ptr<ASTNode> Parser::tail(){
        Token tmp = _in.peek();
        if(!(tmp.type == TokenType::Keyword && tmp.value == "else")) return nullptr;

        _in.next();

        Token tk = _in.peek();
        if(tk.type == TokenType::Bracket && tk.value == "{"){
            return block();
        }else if(tk.type == TokenType::Keyword && tk.value == "if"){
            return if_stmt();
        }

        _in.put_back();
        return nullptr;
    }

    std::unique_ptr<ASTNode> Parser::if_stmt(){
        Token tk = _in.next_match(TokenType::Keyword, "if");
        auto node = std::make_unique<IfStmt>(tk);

        _in.next_match(TokenType::Bracket, "(");
        node->add_child(expr());

        _in.next_match(TokenType::Bracket, ")");
        node->add_child(block());

        auto tmp = tail();
        if(tmp) node->add_child(std::move(tmp));

        return node;
    }

    std::unique_ptr<ASTNode> Parser::for_stmt(){
        Token tk = _in.next_match(TokenType::Keyword, "for");
        auto node = std::make_unique<ForStmt>(tk);

        _in.next_match(TokenType::Bracket, "(");
        node->add_child(declare_stmt());
        _in.next_match(TokenType::Operator, ";");
        node->add_child(expr());
        _in.next_match(TokenType::Operator, ";");
        node->add_child(expr());
        node->add_child(block());

        return node;
    }

    std::unique_ptr<ASTNode> Parser::function_declare_stmt(){

    }
}
