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
