#include "fa/parser/parser.h"

#include<fmt/format.h>

namespace fa {

namespace {

// 赋值运算符（含复合赋值）是否属于“赋值语句”这一层。
// 数据源仍然是 operator_table.h 的 kAssignOps。
[[nodiscard]] bool is_assign_op(std::string_view op){
    for (std::string_view candidate : kAssignOps){
        if (candidate == op) return true;
    }
    return false;
}

// 只有变量能出现在赋值号左边。
[[nodiscard]] bool is_lvalue(const ASTNode& node){
    return node.type() == ASTNodeType::KVariable;
}

}  // namespace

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
            auto unary_expr = std::make_unique<ASTNode>(tk, ASTNodeType::KUnaryExpr);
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
                auto unary_expr = std::make_unique<ASTNode>(look_ahead, ASTNodeType::KUnaryExpr);
                auto node = std::make_unique<Variable>(tk);
                unary_expr->add_child(std::move(node));
                _in.next();
                return unary_expr;
            }
            return std::make_unique<Variable>(tk);
        }

        throw ParserException(fmt::format(
            "unexpected token \"{}\" ({}) at token {}", tk.value, to_string(tk.type), _in.position()));
    }

    std::unique_ptr<ASTNode> Parser::make_binary(Token tk, std::unique_ptr<ASTNode> lhs, std::unique_ptr<ASTNode> rhs){
        auto node = std::make_unique<Expr>(tk, ASTNodeType::KBinaryExpr);
        node->add_child(std::move(lhs));
        node->add_child(std::move(rhs));
        return node;
    }

    std::unique_ptr<ASTNode> Parser::make_assign(Token tk, std::unique_ptr<ASTNode> lhs, std::unique_ptr<ASTNode> rhs){
        auto node = std::make_unique<AssignStmt>(tk);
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

            if (is_assign_op(tk.value)){
                // 赋值右结合，且左侧必须是变量（`a = b = 1` 不再是 `(a = b) = 1`）。
                if (!is_lvalue(*lhs)){
                    throw ParserException(fmt::format(
                        "left side of \"{}\" is not assignable at token {}",
                        tk.value, _in.position() - 1));
                }
                auto rhs = expr(prec);
                lhs = make_assign(tk, std::move(lhs), std::move(rhs));
            }else{
                auto rhs = expr(prec + 1);
                lhs = make_binary(tk, std::move(lhs), std::move(rhs));
            }
        }

       return lhs;
    }

    void Parser::expect_semi(){
        _in.next_match(TokenType::Operator, ";");
    }

    std::unique_ptr<ASTNode> Parser::declare_stmt(){
        _in.next_match(TokenType::Keyword ,"var");

        auto l = primary();
        if (!is_lvalue(*l)){
            throw ParserException(fmt::format(
                "expected variable name after \"var\" at token {}", _in.position()));
        }

        Token tk = _in.next_match(TokenType::Operator, "=");
        auto node = std::make_unique<DeclareStmt>(tk);

        auto r = expr();

        node->add_child(std::move(l));
        node->add_child(std::move(r));

        return node;
    }

    std::unique_ptr<ASTNode> Parser::assign_stmt(){
        auto l = primary();
        if (!is_lvalue(*l)){
            throw ParserException(fmt::format(
                "left side of assignment is not assignable at token {}", _in.position()));
        }

        Token tk = _in.next();
        if (tk.type != TokenType::Operator || !is_assign_op(tk.value)){
            throw ParserException(fmt::format(
                "expected assignment operator but got \"{}\" at token {}",
                tk.value, _in.position() - 1));
        }

        auto node = std::make_unique<AssignStmt>(tk);

        auto r = expr();

        node->add_child(std::move(l));
        node->add_child(std::move(r));

        return node;
    }

    std::unique_ptr<ASTNode> Parser::stmt(){
        Token tk = _in.peek();

        // 空语句：单独一个 ';'。
        if(tk.type == TokenType::Operator && tk.value == ";"){
            _in.next();
            return nullptr;
        }

        if(tk.type == TokenType::Keyword){
            if(tk.value == "var"){
                auto node = declare_stmt();
                expect_semi();
                return node;
            }
            if(tk.value == "fn"){
                return function_declare_stmt();
            }
            if(tk.value == "if"){
                return if_stmt();
            }
            if(tk.value == "for"){
                return for_stmt();
            }
            if(tk.value == "while"){
                return while_stmt();
            }
            if(tk.value == "return"){
                auto node = return_stmt();
                expect_semi();
                return node;
            }
            if(tk.value == "break"){
                auto node = break_stmt();
                expect_semi();
                return node;
            }
            if(tk.value == "continue"){
                auto node = continue_stmt();
                expect_semi();
                return node;
            }
        }

        if(tk.is_valuable() && _in.has(1)){
            const Token& look_ahead = _in.peek(1);
            if(look_ahead.type == TokenType::Operator && is_assign_op(look_ahead.value)){
                auto node = assign_stmt();
                expect_semi();
                return node;
            }
            if(look_ahead.type == TokenType::Bracket && look_ahead.value == "("){
                auto node = call_stmt();
                expect_semi();
                return node;
            }
        }

        throw ParserException(fmt::format(
            "unexpected token \"{}\" ({}) at token {}", tk.value, to_string(tk.type), _in.position()));
    }

    std::unique_ptr<ASTNode> Parser::block(){
        Token tk = _in.next_match(TokenType::Bracket, "{");
        auto node = std::make_unique<Block>(tk);
        while(true){
            Token tmp = _in.peek();
            if(tmp.type == TokenType::Bracket && tmp.value == "}"){
                _in.next();
                break;
            }
            if(tmp.type == TokenType::End){
                throw ParserException(fmt::format(
                    "unterminated block: expected \"}}\" at token {}", _in.position()));
            }

            if(auto s = stmt()) node->add_child(std::move(s));
        }
        return node;
    }

    std::unique_ptr<ASTNode> Parser::program(){
        // 顶层不加 {}：用第一个 token（空程序就是 End）作为 Program 节点的锚点，不消耗。
        Token tk = _in.has() ? _in.peek() : Token::eof();
        auto node = std::make_unique<Program>(tk);

        while(_in.has() && _in.peek().type != TokenType::End){
            if(auto s = stmt()) node->add_child(std::move(s));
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
        }
        if(tk.type == TokenType::Keyword && tk.value == "if"){
            return if_stmt();
        }

        throw ParserException(fmt::format(
            "expected \"{{\" or \"if\" after \"else\" but got \"{}\" at token {}",
            tk.value, _in.position()));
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
        // init 可以是 var 声明或赋值；结尾的 ';' 由 for 自己消费。
        if(_in.peek().type == TokenType::Keyword && _in.peek().value == "var"){
            node->add_child(declare_stmt());
        }else{
            node->add_child(assign_stmt());
        }
        _in.next_match(TokenType::Operator, ";");

        node->add_child(expr());
        _in.next_match(TokenType::Operator, ";");

        node->add_child(expr());
        _in.next_match(TokenType::Bracket, ")");

        node->add_child(block());

        return node;
    }

    std::unique_ptr<ASTNode> Parser::parse_type(){
        Token tk = _in.next();
        if(!tk.is_type()){
            throw ParserException(fmt::format(
                "expected type but got \"{}\" at token {}", tk.value, _in.position() - 1));
        }
        return std::make_unique<Type>(tk);
    }

    // 形参列表：(type name, type name, ...)。
    // FunctionArgs 的子节点按 [Type, Variable, Type, Variable, ...] 排列。
    std::unique_ptr<ASTNode> Parser::param_list(){
        Token tk = _in.next_match(TokenType::Bracket, "(");
        auto node = std::make_unique<FunctionArgs>(tk);

        if(_in.peek().type == TokenType::Bracket && _in.peek().value == ")"){
            _in.next();
            return node;
        }

        while(true){
            node->add_child(parse_type());

            Token name = _in.next();
            if(!name.is_valuable()){
                throw ParserException(fmt::format(
                    "expected parameter name but got \"{}\" at token {}",
                    name.value, _in.position() - 1));
            }
            node->add_child(std::make_unique<Variable>(name));

            Token sep = _in.peek();
            if(sep.type == TokenType::Bracket && sep.value == ")"){
                _in.next();
                break;
            }
            _in.next_match(TokenType::Operator, ",");
        }

        return node;
    }

    // 实参列表：(expr, expr, ...)。
    std::unique_ptr<ASTNode> Parser::call_args(){
        Token tk = _in.next_match(TokenType::Bracket, "(");
        auto node = std::make_unique<FunctionArgs>(tk);

        if(_in.peek().type == TokenType::Bracket && _in.peek().value == ")"){
            _in.next();
            return node;
        }

        while(true){
            node->add_child(expr());

            Token sep = _in.peek();
            if(sep.type == TokenType::Bracket && sep.value == ")"){
                _in.next();
                break;
            }
            _in.next_match(TokenType::Operator, ",");
        }

        return node;
    }

    std::unique_ptr<ASTNode> Parser::function_declare_stmt(){
        Token tk = _in.next_match(TokenType::Keyword, "fn");
        auto node = std::make_unique<FunctionDeclareStmt>(tk);

        Token name = _in.next();
        if(!name.is_valuable()){
            throw ParserException(fmt::format(
                "expected function name but got \"{}\" at token {}",
                name.value, _in.position() - 1));
        }
        node->add_child(std::make_unique<Variable>(name));
        node->add_child(param_list());

        // 返回类型可省略（void）。
        if(_in.peek().is_type()){
            node->add_child(parse_type());
        }

        node->add_child(block());

        return node;
    }

    std::unique_ptr<ASTNode> Parser::return_stmt(){
        Token tk = _in.next_match(TokenType::Keyword, "return");
        auto node = std::make_unique<ReturnStmt>(tk);

        // `return;` 合法，返回 void。
        Token next = _in.peek();
        const bool empty = next.type == TokenType::Operator && next.value == ";";
        if(!empty){
            node->add_child(expr());
        }
        return node;
    }

    std::unique_ptr<ASTNode> Parser::call_stmt(){
        Token tk = _in.next();  // 被调函数名；stmt() 已确认后面是 '('
        auto node = std::make_unique<CallStmt>(tk);
        node->add_child(std::make_unique<Variable>(tk));
        node->add_child(call_args());
        return node;
    }

    std::unique_ptr<ASTNode> Parser::while_stmt(){
        Token tk = _in.next_match(TokenType::Keyword, "while");
        auto node = std::make_unique<WhileStmt>(tk);
        _in.next_match(TokenType::Bracket, "(");
        node->add_child(expr());
        _in.next_match(TokenType::Bracket, ")");

        node->add_child(block());
        return node;
    }

    std::unique_ptr<ASTNode> Parser::break_stmt(){
        Token tk = _in.next_match(TokenType::Keyword, "break");
        auto node = std::make_unique<BreakStmt>(tk);
        return node;
    }

    std::unique_ptr<ASTNode> Parser::continue_stmt(){
        Token tk = _in.next_match(TokenType::Keyword, "continue");
        auto node = std::make_unique<ContinueStmt>(tk);
        return node;
    }

}
