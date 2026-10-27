#include<string>
#include<string_view>
#include<span>
#include<vector>

#include<catch2/catch_test_macros.hpp>

#include<fa/common/operator_table.h>
#include<fa/lexer/lexer.h>
#include<fa/lexer/source.h>
#include<fa/lexer/token.h>

using namespace fa;

namespace{

// tokenize() 末尾总会追加 End 哨兵；用例只看真正的 token，所以先去掉它。
std::vector<Token> lex_all(Lexer& lexer) {
    std::vector<Token> tokens = lexer.tokenize();
    if (!tokens.empty() && tokens.back().type == TokenType::End) tokens.pop_back();
    return tokens;
}

}  // namespace

// 证明这套表确实是编译期常量：parser 里可以直接拿优先级做 constexpr 判断。
static_assert(precedence("*") > precedence("+"), "乘法必须比加法紧");
static_assert(precedence("+") > precedence("<<"), "加减必须比移位紧");
static_assert(precedence("=") == kPrecLowest, "赋值是最松的一层");
static_assert(precedence("=") < precedence("||"), "赋值必须比逻辑或松");

// 嵌套表也是编译期常量：层号直接当下标，层内是符号 span。
static_assert(kPrecLowest == 0, "层号从 0 开始连续排，不留空层");
static_assert(kPrecHighest == 10, "最高一层是乘除模");
static_assert(operators_at(0).size() == 11, "赋值层 11 个符号");
static_assert(operators_at(9).size() == 2, "加减同层");
static_assert(operators_at(10).size() == 3, "乘、除、模同层");
static_assert(operators_at(kPrecNone).empty(), "kPrecNone 取不到层");
static_assert(operators_at(kPrecHighest + 1).empty(), "越界返回空 span");
static_assert(kMaxOperatorLength == 3, "最长运算符是 '<<=' 这种 3 字符符号");

// ',' 不是运算符：既没有优先级，也不该被认成运算符
static_assert(precedence(",") == kPrecNone, "',' 不是二元运算符");
static_assert(!is_binary(","), "',' 不是二元运算符");
static_assert(!is_operator_symbol(","), "',' 不进运算符表");

// 前缀一元运算符：parser 不再自己写一份符号列表，只问这张表。
static_assert(is_prefix_unary("!") && is_prefix_unary("~"), "! ~ 可作前缀");
static_assert(is_prefix_unary("++") && is_prefix_unary("--"), "++ -- 可作前缀");
static_assert(is_prefix_unary("+") && is_prefix_unary("-"), "+ - 可作正负号");
static_assert(!is_prefix_unary("=="), "比较运算符不能当前缀");
static_assert(!is_prefix_unary("*"), "* 不能当前缀");
static_assert(!is_prefix_unary(","), "',' 不是前缀一元");

// 表本身是 constexpr，理论上下面这些断言也可以写成 static_assert；
// 用 TEST_CASE 是为了失败时能直接看到是哪个符号的优先级不对。
TEST_CASE("operator table: 二元优先级从松到紧") {
    auto p = [](std::string_view symbol) { return precedence(symbol); };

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

    // 赋值比逻辑或松，并且是最松的一层
    REQUIRE(p("=") == kPrecLowest);
    REQUIRE(p("=") < p("||"));
    // 逗号不是运算符
    REQUIRE(p(",") == kPrecNone);
    REQUIRE_FALSE(is_operator_symbol(","));
    // 复合赋值与 "=" 同级
    REQUIRE(p("+=") == p("="));
    REQUIRE(p("<<=") == p("="));
}

TEST_CASE("operator table: 一元符号不参与优先级") {
    // 一元运算符只在 lexer 里有意义，不应该被当成二元运算符
    for (std::string_view symbol : {"!", "~", "++", "--"}) {
        INFO("symbol = " << std::string(symbol));
        REQUIRE(precedence(symbol) == kPrecNone);
        REQUIRE_FALSE(is_binary(symbol));
        // 但它们仍然是合法运算符（lexer 靠这张表切 token）
        REQUIRE(is_operator_symbol(symbol));
    }

    // '-' '+' 同时是一元也是二元，这里只关心它的二元优先级
    REQUIRE(is_binary("-"));
    REQUIRE(is_binary("+"));

    // 非运算符
    for (std::string_view symbol : {"->", ";", ",", "", "a"}) {
        INFO("symbol = " << std::string(symbol));
        REQUIRE(precedence(symbol) == kPrecNone);
        REQUIRE_FALSE(is_binary(symbol));
        REQUIRE_FALSE(is_operator_symbol(symbol));
    }
}

TEST_CASE("operator table: 表里的每个符号都能被 lexer 切成同一个 token") {
    auto check = [](std::string_view symbol) {
        Lexer lexer{Source{std::string(symbol)}};
        const std::vector<Token> tokens = lex_all(lexer);

        INFO("symbol = " << std::string(symbol));
        REQUIRE(tokens.size() == 1);
        REQUIRE(tokens[0].type == TokenType::Operator);
        REQUIRE(tokens[0].value == symbol);
    };

    // 优先级表里的二元符号 + 表外的一元符号，lexer 都得能切出来
    for (const std::span<const std::string_view>& level : kPrecedenceTable) {
        for (std::string_view symbol : level) check(symbol);
    }
    for (std::string_view symbol : kUnaryOperators) check(symbol);
}

TEST_CASE("operator table: lexer 最长匹配") {
    SECTION("相邻运算符按最长优先切分") {
        Lexer lexer{Source{std::string("a<<=b++")}};
        const std::vector<Token> tokens = lex_all(lexer);
        REQUIRE(tokens.size() == 4);
        REQUIRE(tokens[1].value == "<<=");
        REQUIRE(tokens[3].value == "++");
    }

    SECTION("贪心失败时回退到更短的符号") {
        // "<<<" 里 "<<=" 不匹配，应切成 "<<" + "<"
        Lexer lexer{Source{std::string("a<<<b")}};
        const std::vector<Token> tokens = lex_all(lexer);
        REQUIRE(tokens.size() == 4);
        REQUIRE(tokens[1].value == "<<");
        REQUIRE(tokens[2].value == "<");
    }

    SECTION("分隔符仍是 Operator token，但不进优先级表") {
        for (std::string_view separator : {";", ","}) {
            INFO("separator = " << std::string(separator));
            Lexer lexer{Source{std::string("a") + std::string(separator) + "b"}};
            const std::vector<Token> tokens = lex_all(lexer);
            REQUIRE(tokens.size() == 3);
            REQUIRE(tokens[1].type == TokenType::Operator);
            REQUIRE(tokens[1].value == separator);
            REQUIRE_FALSE(is_binary(separator));
            REQUIRE_FALSE(is_operator_symbol(separator));
        }
    }
}

TEST_CASE("operator table: 二级嵌套表的层号就是优先级") {
    SECTION("每一层里每个符号的优先级都等于层号") {
        for (std::size_t level = 0; level < kPrecedenceTable.size(); ++level) {
            for (std::string_view symbol : kPrecedenceTable[level]) {
                INFO("level = " << level << ", symbol = " << std::string(symbol));
                REQUIRE(precedence(symbol) == static_cast<std::int8_t>(level));
            }
        }
    }

    SECTION("同一层里的符号不会重复") {
        for (std::size_t level = 0; level < kPrecedenceTable.size(); ++level) {
            const std::span<const std::string_view> row = kPrecedenceTable[level];
            for (std::size_t i = 0; i < row.size(); ++i) {
                for (std::size_t j = i + 1; j < row.size(); ++j) {
                    INFO("level = " << level << ", " << row[i] << " vs " << row[j]);
                    REQUIRE(row[i] != row[j]);
                }
            }
        }
    }

    SECTION("没有空层，越界层拿到空 span") {
        for (std::int8_t level = kPrecLowest; level <= kPrecHighest; ++level) {
            INFO("level = " << static_cast<int>(level));
            REQUIRE_FALSE(operators_at(level).empty());
        }
        REQUIRE(operators_at(kPrecNone).empty());
        REQUIRE(operators_at(kPrecHighest + 1).empty());
        REQUIRE(operators_at(kPrecLowest - 1).empty());
    }

    SECTION("一元运算符不在优先级表里，但仍是合法运算符") {
        for (std::string_view symbol : kUnaryOperators) {
            INFO("symbol = " << std::string(symbol));
            REQUIRE(precedence(symbol) == kPrecNone);
            REQUIRE_FALSE(is_binary(symbol));
            REQUIRE(is_operator_symbol(symbol));
            REQUIRE(is_prefix_unary(symbol));
        }
    }

    SECTION("前缀一元 = 一元符号 + 借用作正负号的加减") {
        // parser 的前缀判断和这张表必须是同一份事实，否则又会出现"表里有、parser 不认"。
        for (const std::span<const std::string_view>& level : kPrecedenceTable) {
            for (std::string_view symbol : level) {
                INFO("symbol = " << std::string(symbol));
                const bool is_sign = symbol == "+" || symbol == "-";
                REQUIRE(is_prefix_unary(symbol) == is_sign);
            }
        }
    }
}

TEST_CASE("operator table: parser 视角按层从松到紧遍历") {
    // E(kPrecLowest) 最松，E(kPrecHighest) 最紧；空层自动跳过。
    std::vector<std::string_view> visited;
    for (std::int8_t level = kPrecLowest; level <= kPrecHighest; ++level) {
        for (std::string_view symbol : operators_at(level)) visited.push_back(symbol);
    }

    // 29 = 33 个运算符 - 4 个一元符号（','、';' 不在表里）
    REQUIRE(visited.size() == 29);
    for (std::string_view symbol : visited) {
        INFO("symbol = " << std::string(symbol));
        REQUIRE(is_binary(symbol));
    }

    // 层号越大绑定越紧：后一层的优先级严格大于前一层
    std::int8_t previous = kPrecNone;
    for (std::int8_t level = kPrecLowest; level <= kPrecHighest; ++level) {
        if (operators_at(level).empty()) continue;
        const std::int8_t current = precedence(operators_at(level)[0]);
        REQUIRE(current > previous);
        previous = current;
    }
}
