#include<sstream>
#include<string>
#include<string_view>
#include<utility>
#include<vector>

#include<catch2/catch_test_macros.hpp>

#include<fa/lexer/lexer.h>
#include<fa/lexer/source.h>
#include<fa/parser/ast_node.h>
#include<fa/parser/parser.h>
#include<fa/parser/parser_exception.h>

using namespace fa;

namespace{

// Token::value 是指向 Source buffer 的 string_view，所以 Lexer 必须比 AST 活得久。
struct Parsed{
    explicit Parsed(std::string text)
        : lexer(Lexer{Source{std::move(text)}}),
          tokens(lexer.tokenize()){}

    Lexer lexer;
    std::vector<Token> tokens;
};

void parse_only(std::string text){
    Parsed p{std::move(text)};
    Parser parser{p.tokens};
    [[maybe_unused]] auto root = parser.program();
}

// 没有抛异常时返回空串。
std::string parse_error(std::string text){
    try{
        parse_only(std::move(text));
    }catch(const ParserException& e){
        return e.message();
    }
    return {};
}

}  // namespace

TEST_CASE("parser: 分号结尾的简单语句") {
    Parsed p{"var a = 1; a = 2; a += 3; f(1, 2);"};
    Parser parser{p.tokens};
    auto root = parser.program();

    REQUIRE(root->type() == ASTNodeType::KProgram);
    REQUIRE(root->child_count() == 4);

    CHECK(root->child(0)->type() == ASTNodeType::KDeclareStmt);
    CHECK(root->child(1)->type() == ASTNodeType::KAssignStmt);
    CHECK(root->child(2)->type() == ASTNodeType::KAssignStmt);
    CHECK(root->child(2)->token().value == "+=");

    const ASTNode* call = root->child(3);
    CHECK(call->type() == ASTNodeType::KCallStmt);
    CHECK(call->token().value == "f");
    REQUIRE(call->child_count() == 2);
    CHECK(call->child(0)->type() == ASTNodeType::KVariable);
    CHECK(call->child(1)->type() == ASTNodeType::KFunctionArgs);
    CHECK(call->child(1)->child_count() == 2);
}

TEST_CASE("parser: 空语句被跳过") {
    Parsed p{";; var a = 1; ;"};
    Parser parser{p.tokens};
    auto root = parser.program();

    REQUIRE(root->child_count() == 1);
    CHECK(root->child(0)->type() == ASTNodeType::KDeclareStmt);
}

TEST_CASE("parser: if / else / else if") {
    Parsed p{"if (a == 1) { a = 2; } else if (b) { } else { }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    REQUIRE(root->child_count() == 1);
    const ASTNode* node = root->child(0);
    CHECK(node->type() == ASTNodeType::KIfStmt);
    REQUIRE(node->child_count() == 3);
    CHECK(node->child(0)->type() == ASTNodeType::KBinaryExpr);
    CHECK(node->child(1)->type() == ASTNodeType::KBlock);
    CHECK(node->child(2)->type() == ASTNodeType::KIfStmt);
}

TEST_CASE("parser: while 循环的 cond 与 body") {
    Parsed p{"while (i < 3) { i = i + 1; }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    REQUIRE(root->child_count() == 1);
    const ASTNode* node = root->child(0);
    CHECK(node->type() == ASTNodeType::KWhileStmt);
    REQUIRE(node->child_count() == 2);  // cond + body
    CHECK(node->child(0)->type() == ASTNodeType::KBinaryExpr);
    CHECK(node->child(0)->token().value == "<");
    CHECK(node->child(1)->type() == ASTNodeType::KBlock);
    REQUIRE(node->child(1)->child_count() == 1);
    CHECK(node->child(1)->child(0)->type() == ASTNodeType::KAssignStmt);
}

TEST_CASE("parser: while 允许空块、一元条件与嵌套") {
    Parsed p{"while (!ready) { } while (a) { while (b) { } }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    REQUIRE(root->child_count() == 2);

    const ASTNode* first = root->child(0);
    CHECK(first->type() == ASTNodeType::KWhileStmt);
    REQUIRE(first->child_count() == 2);
    CHECK(first->child(0)->type() == ASTNodeType::KUnaryExpr);
    CHECK(first->child(0)->token().value == "!");
    CHECK(first->child(0)->child(0)->type() == ASTNodeType::KVariable);
    CHECK(first->child(1)->type() == ASTNodeType::KBlock);
    CHECK(first->child(1)->child_count() == 0);

    const ASTNode* outer = root->child(1);
    CHECK(outer->type() == ASTNodeType::KWhileStmt);
    const ASTNode* inner = outer->child(1)->child(0);
    CHECK(inner->type() == ASTNodeType::KWhileStmt);
    CHECK(inner->child(1)->type() == ASTNodeType::KBlock);
}

TEST_CASE("parser: 函数体内的 while") {
    Parsed p{"fn countdown(int n) int { while (n > 0) { n = n - 1; } return n; }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    const ASTNode* fn = root->child(0);
    REQUIRE(fn->type() == ASTNodeType::KFunctionDeclareStmt);
    REQUIRE(fn->child_count() == 4);  // name, params, return type, block
    const ASTNode* body = fn->child(3);
    REQUIRE(body->type() == ASTNodeType::KBlock);
    REQUIRE(body->child_count() == 2);
    CHECK(body->child(0)->type() == ASTNodeType::KWhileStmt);
    CHECK(body->child(1)->type() == ASTNodeType::KReturnStmt);
}

TEST_CASE("parser: AST to_string 输出 while 节点") {
    Parsed p{"while (a) { }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    CHECK(to_string(*root) ==
          "program\n"
          "  while\n"
          "    variable a\n"
          "    block\n");
}

TEST_CASE("parser: while 语法错误有明确信息") {
    CHECK(parse_error("while (a { }").find("expected \")\"") != std::string::npos);
    CHECK(parse_error("while (a) b = 1;").find("expected \"{\"") != std::string::npos);
    CHECK(parse_error("while () { }").find("unexpected token") != std::string::npos);
}

TEST_CASE("parser: for 循环包含右括号与 init/cond/incr") {
    Parsed p{"for (var i = 0; i < 3; i = i + 1) { }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    REQUIRE(root->child_count() == 1);
    const ASTNode* node = root->child(0);
    CHECK(node->type() == ASTNodeType::KForStmt);
    REQUIRE(node->child_count() == 4);
    CHECK(node->child(0)->type() == ASTNodeType::KDeclareStmt);
    CHECK(node->child(1)->type() == ASTNodeType::KBinaryExpr);
    CHECK(node->child(2)->type() == ASTNodeType::KAssignStmt);
    CHECK(node->child(3)->type() == ASTNodeType::KBlock);
}

TEST_CASE("parser: for 的 init 允许赋值、incr 允许 ++") {
    Parsed p{"for (i = 0; i < 3; i++) { }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    const ASTNode* node = root->child(0);
    CHECK(node->type() == ASTNodeType::KForStmt);
    REQUIRE(node->child_count() == 4);
    CHECK(node->child(0)->type() == ASTNodeType::KAssignStmt);
    CHECK(node->child(2)->type() == ASTNodeType::KUnaryExpr);
}

TEST_CASE("parser: while 循环体中的 break 与 continue") {
    Parsed p{"while (a) { break; continue; }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    REQUIRE(root->child_count() == 1);
    const ASTNode* loop = root->child(0);
    REQUIRE(loop->type() == ASTNodeType::KWhileStmt);

    const ASTNode* body = loop->child(1);
    REQUIRE(body->type() == ASTNodeType::KBlock);
    REQUIRE(body->child_count() == 2);

    const ASTNode* brk = body->child(0);
    CHECK(brk->type() == ASTNodeType::KBreakStmt);
    CHECK(brk->token().value == "break");
    CHECK(brk->is_leaf());

    const ASTNode* cont = body->child(1);
    CHECK(cont->type() == ASTNodeType::KContinueStmt);
    CHECK(cont->token().value == "continue");
    CHECK(cont->is_leaf());
}

TEST_CASE("parser: for 循环体内嵌套 if 的 break / continue") {
    Parsed p{"for (i = 0; i < 3; i++) { if (a) { break; } else { continue; } }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    REQUIRE(root->child_count() == 1);
    const ASTNode* loop = root->child(0);
    REQUIRE(loop->type() == ASTNodeType::KForStmt);

    const ASTNode* body = loop->child(3);
    REQUIRE(body->type() == ASTNodeType::KBlock);
    REQUIRE(body->child_count() == 1);

    const ASTNode* node = body->child(0);
    REQUIRE(node->type() == ASTNodeType::KIfStmt);
    REQUIRE(node->child_count() == 3);
    CHECK(node->child(1)->child(0)->type() == ASTNodeType::KBreakStmt);
    CHECK(node->child(2)->child(0)->type() == ASTNodeType::KContinueStmt);
}

TEST_CASE("parser: 函数声明带形参与返回类型") {
    Parsed p{"fn add(int a, int b) int { return a + b; }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    REQUIRE(root->child_count() == 1);
    const ASTNode* fn = root->child(0);
    CHECK(fn->type() == ASTNodeType::KFunctionDeclareStmt);
    REQUIRE(fn->child_count() == 4);
    CHECK(fn->child(0)->type() == ASTNodeType::KVariable);
    CHECK(fn->child(0)->token().value == "add");

    const ASTNode* params = fn->child(1);
    CHECK(params->type() == ASTNodeType::KFunctionArgs);
    REQUIRE(params->child_count() == 4);
    CHECK(params->child(0)->type() == ASTNodeType::KType);
    CHECK(params->child(1)->type() == ASTNodeType::KVariable);
    CHECK(params->child(2)->type() == ASTNodeType::KType);
    CHECK(params->child(3)->type() == ASTNodeType::KVariable);

    CHECK(fn->child(2)->type() == ASTNodeType::KType);
    CHECK(fn->child(2)->token().value == "int");
    CHECK(fn->child(3)->type() == ASTNodeType::KBlock);
}

TEST_CASE("parser: void 函数与空 return") {
    Parsed p{"fn f() { return; }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    const ASTNode* fn = root->child(0);
    CHECK(fn->type() == ASTNodeType::KFunctionDeclareStmt);
    REQUIRE(fn->child_count() == 3);  // name, params, block（无返回类型）
    const ASTNode* ret = fn->child(2)->child(0);
    CHECK(ret->type() == ASTNodeType::KReturnStmt);
    CHECK(ret->child_count() == 0);
}

TEST_CASE("parser: 赋值右结合") {
    Parsed p{"a = b = 1;"};
    Parser parser{p.tokens};
    auto root = parser.program();

    REQUIRE(root->child_count() == 1);
    const ASTNode* assign = root->child(0);
    CHECK(assign->type() == ASTNodeType::KAssignStmt);
    REQUIRE(assign->child_count() == 2);
    CHECK(assign->child(0)->type() == ASTNodeType::KVariable);
    CHECK(assign->child(1)->type() == ASTNodeType::KAssignStmt);
}

TEST_CASE("parser: AST to_string 输出缩略树") {
    Parsed p{"var a = 1 + 2;"};
    Parser parser{p.tokens};
    auto root = parser.program();

    CHECK(to_string(*root) ==
          "program\n"
          "  declare\n"
          "    variable a\n"
          "    binary_expr +\n"
          "      scalar 1\n"
          "      scalar 2\n");
}

TEST_CASE("parser: AST to_string 输出 break / continue") {
    Parsed p{"while (a) { break; continue; }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    CHECK(to_string(*root) ==
          "program\n"
          "  while\n"
          "    variable a\n"
          "    block\n"
          "      break\n"
          "      continue\n");
}

TEST_CASE("parser: AST operator<< 与 to_string 一致") {
    Parsed p{"fn f(int a) { return a; }"};
    Parser parser{p.tokens};
    auto root = parser.program();

    std::ostringstream os;
    os << *root;
    CHECK(os.str() == to_string(*root));
    CHECK(os.str().find("variable f") != std::string::npos);
    CHECK(os.str().find("type int") != std::string::npos);
}

TEST_CASE("parser: 非法左值与未闭合 block 有明确错误") {
    CHECK(parse_error("var 1 = 2;").find("expected variable name") != std::string::npos);
    CHECK(parse_error("1 = 2;").find("unexpected token") != std::string::npos);
    CHECK(parse_error("a + b = 1;").find("unexpected token") != std::string::npos);
    CHECK(parse_error("fn f() {").find("unterminated block") != std::string::npos);
    CHECK(parse_error("if (a) { } else b = 1;").find("after \"else\"") != std::string::npos);
}

TEST_CASE("parser: break / continue 缺少分号或带操作数时报错") {
    CHECK(parse_error("while (a) { break }").find("expected \";\"") != std::string::npos);
    CHECK(parse_error("continue 1;").find("expected \";\"") != std::string::npos);
}
