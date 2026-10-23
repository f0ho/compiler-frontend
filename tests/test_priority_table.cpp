#include<string>
#include<string_view>
#include<vector>

#include<catch2/catch_test_macros.hpp>

#include<fa/common/operator_table.h>
#include<fa/lexer/lexer.h>
#include<fa/lexer/source.h>
#include<fa/lexer/token.h>
#include<fa/parser/priority_table.h>

using namespace fa;

// 证明这套表确实是编译期常量：parser 里可以直接拿优先级做 constexpr 判断。
static_assert(PriorityTable::precedence("*") > PriorityTable::precedence("+"), "乘法必须比加法紧");
static_assert(PriorityTable::precedence("+") > PriorityTable::precedence("<<"), "加减必须比移位紧");
static_assert(PriorityTable::precedence("=") > PriorityTable::precedence(","), "赋值必须比逗号紧");
static_assert(PriorityTable::precedence("=") < PriorityTable::precedence("||"), "赋值必须比逻辑或松");

// 表本身是 constexpr，理论上下面这些断言也可以写成 static_assert；
// 用 TEST_CASE 是为了失败时能直接看到是哪个符号的优先级不对。
TEST_CASE("priority table: 二元优先级从松到紧") {
    auto p = [](std::string_view symbol) { return PriorityTable::precedence(symbol); };

    REQUIRE(p("||") < p("&&"));
    REQUIRE(p("&&") < p("|"));
    REQUIRE(p("|") < p("^"));
    REQUIRE(p("^") < p("&"));
    REQUIRE(p("&") < p("=="));
    REQUIRE(p("==") == p("!="));
    REQUIRE(p("==") < p("<"));
    REQUIRE(p("<") == p(">="));
    REQUIRE(p("<") < p("<<"));
    REQUIRE(p("<<") < p("+"));
    REQUIRE(p("+") == p("-"));
    REQUIRE(p("+") < p("*"));
    REQUIRE(p("*") == p("%"));

    // 赋值比逻辑或松，比逗号紧
    REQUIRE(p("=") < p("||"));
    REQUIRE(p("=") > p(","));
    // 复合赋值与 "=" 同级
    REQUIRE(p("+=") == p("="));
    REQUIRE(p("<<=") == p("="));
}

TEST_CASE("priority table: 一元符号不参与优先级") {
    // 一元运算符只在 lexer 里有意义，不应该被当成二元运算符
    for (std::string_view symbol : {"!", "~", "++", "--"}) {
        INFO("symbol = " << std::string(symbol));
        REQUIRE(PriorityTable::precedence(symbol) == kPrecNone);
        REQUIRE_FALSE(PriorityTable::is_binary(symbol));
        // 但它们仍然是合法运算符（lexer 靠这张表切 token）
        REQUIRE(is_operator_symbol(symbol));
    }

    // '-' '+' 同时是一元也是二元，这里只关心它的二元优先级
    REQUIRE(PriorityTable::is_binary("-"));
    REQUIRE(PriorityTable::is_binary("+"));

    // 非运算符
    for (std::string_view symbol : {"->", ";", "", "a"}) {
        INFO("symbol = " << std::string(symbol));
        REQUIRE(PriorityTable::precedence(symbol) == kPrecNone);
        REQUIRE_FALSE(PriorityTable::is_binary(symbol));
        REQUIRE_FALSE(is_operator_symbol(symbol));
    }
}

TEST_CASE("priority table: 表里的每个符号都能被 lexer 切成同一个 token") {
    for (const OperatorInfo& info : kOperatorTable) {
        Lexer lexer{Source{std::string(info.symbol)}};
        const std::vector<Token> tokens = lexer.tokenize();

        INFO("symbol = " << std::string(info.symbol));
        REQUIRE(tokens.size() == 1);
        REQUIRE(tokens[0].type == TokenType::Operator);
        REQUIRE(tokens[0].value == info.symbol);
    }
}

TEST_CASE("priority table: lexer 最长匹配") {
    SECTION("相邻运算符按最长优先切分") {
        Lexer lexer{Source{std::string("a<<=b++")}};
        const std::vector<Token> tokens = lexer.tokenize();
        REQUIRE(tokens.size() == 4);
        REQUIRE(tokens[1].value == "<<=");
        REQUIRE(tokens[3].value == "++");
    }

    SECTION("贪心失败时回退到更短的符号") {
        // "<<<" 里 "<<=" 不匹配，应切成 "<<" + "<"
        Lexer lexer{Source{std::string("a<<<b")}};
        const std::vector<Token> tokens = lexer.tokenize();
        REQUIRE(tokens.size() == 4);
        REQUIRE(tokens[1].value == "<<");
        REQUIRE(tokens[2].value == "<");
    }

    SECTION("分号仍是 Operator token，但不进优先级表") {
        Lexer lexer{Source{std::string("a;b")}};
        const std::vector<Token> tokens = lexer.tokenize();
        REQUIRE(tokens.size() == 3);
        REQUIRE(tokens[1].type == TokenType::Operator);
        REQUIRE(tokens[1].value == ";");
        REQUIRE_FALSE(PriorityTable::is_binary(";"));
    }
}
