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

// 证明这套表确实是编译期常量：parser 里可以直接拿优先级做 constexpr/模板参数。
static_assert(PriorityTable::precedence("*", OperatorForm::Binary) >
                  PriorityTable::precedence("+", OperatorForm::Binary),
              "乘法必须比加法紧");
static_assert(PriorityTable::precedence("=", OperatorForm::Binary) >
                  PriorityTable::precedence(",", OperatorForm::Binary),
              "赋值必须比逗号紧");
static_assert(PriorityTable::precedence("++", OperatorForm::Postfix) >
                  PriorityTable::precedence("++", OperatorForm::Prefix),
              "后缀必须比前缀紧");

// 表本身是 constexpr，理论上下面这些断言也可以写成 static_assert；
// 用 TEST_CASE 是为了失败时能直接看到是哪个符号的优先级不对。
TEST_CASE("priority table: 二元优先级从松到紧") {
    using F = OperatorForm;
    auto binary = [](std::string_view symbol) {
        return PriorityTable::precedence(symbol, F::Binary);
    };

    REQUIRE(binary("||") < binary("&&"));
    REQUIRE(binary("&&") < binary("|"));
    REQUIRE(binary("|") < binary("^"));
    REQUIRE(binary("^") < binary("&"));
    REQUIRE(binary("&") < binary("=="));
    REQUIRE(binary("==") == binary("!="));
    REQUIRE(binary("==") < binary("<"));
    REQUIRE(binary("<") == binary(">="));
    REQUIRE(binary("<") < binary("<<"));
    REQUIRE(binary("<<") < binary("+"));
    REQUIRE(binary("+") == binary("-"));
    REQUIRE(binary("+") < binary("*"));
    REQUIRE(binary("*") == binary("%"));

    // 赋值比逻辑或松、比逗号紧（和 C 一致：a = 1, b = 2 解析成 (a=1), (b=2)）
    REQUIRE(binary("=") < binary("||"));
    REQUIRE(binary("=") > binary(","));
    // 复合赋值的优先级与 "=" 相同
    REQUIRE(binary("+=") == binary("="));
    REQUIRE(binary("<<=") == binary("="));
}

TEST_CASE("priority table: 一元与后缀") {
    using F = OperatorForm;

    // '-', '+' 同时有二元和一元形态；前缀一元比乘法紧。
    REQUIRE(PriorityTable::supports("-", F::Binary));
    REQUIRE(PriorityTable::supports("-", F::Prefix));
    REQUIRE_FALSE(PriorityTable::supports("-", F::Postfix));
    REQUIRE(PriorityTable::precedence("-", F::Prefix) > PriorityTable::precedence("*", F::Binary));

    // '!' '~' 只有前缀形态
    for (std::string_view symbol : {"!", "~"}) {
        REQUIRE_FALSE(PriorityTable::supports(symbol, F::Binary));
        REQUIRE(PriorityTable::supports(symbol, F::Prefix));
    }

    // '++' '--' 有前缀和后缀两种一元形态，后缀比前缀紧（a+++b -> (a++)+(b) 的基础）
    for (std::string_view symbol : {"++", "--"}) {
        REQUIRE_FALSE(PriorityTable::supports(symbol, F::Binary));
        REQUIRE(PriorityTable::precedence(symbol, F::Postfix) >
                PriorityTable::precedence(symbol, F::Prefix));
    }

    // 非运算符
    for (std::string_view symbol : {"->", ";", "", "a"}) {
        REQUIRE_FALSE(PriorityTable::supports(symbol, F::Binary));
        REQUIRE_FALSE(PriorityTable::supports(symbol, F::Prefix));
        REQUIRE_FALSE(PriorityTable::supports(symbol, F::Postfix));
        REQUIRE(PriorityTable::find(symbol) == nullptr);
    }
}

TEST_CASE("priority table: 结合性") {
    REQUIRE(PriorityTable::is_right_associative("="));
    REQUIRE(PriorityTable::is_right_associative(">>="));
    REQUIRE_FALSE(PriorityTable::is_right_associative("+"));
    REQUIRE_FALSE(PriorityTable::is_right_associative("&&"));

    // 纯一元符号没有二元形态，不该被当成右结合
    REQUIRE_FALSE(PriorityTable::is_right_associative("!"));
    REQUIRE_FALSE(PriorityTable::is_right_associative("++"));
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
        REQUIRE(PriorityTable::find(";") == nullptr);
    }
}
