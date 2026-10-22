#include <sstream>
#include <string>
#include <string_view>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include <fa/common/alpha_helper.h>
#include <fa/common/cursor.h>
#include <fa/lexer/lexer.h>
#include <fa/lexer/source.h>
#include <fa/lexer/token.h>

using namespace fa;

namespace {

std::string dump(const Token& tk) {
    std::ostringstream os;
    os << tk;
    return os.str();
}

void skip_space(Cursor<char>& it) {
    while (it.has() && (it.peek() == ' ' || it.peek() == '\t' ||
                        it.peek() == '\n' || it.peek() == '\r')) {
        it.next();
    }
}

}  // namespace

// 用宏而不是函数，这样失败位置指向调用处（行号），并且会打印出实际 token。
#define ASSERT_TOKEN(token, expected_type, expected_value) \
    do {                                                   \
        INFO("token = " << dump(token));                   \
        CHECK((token).type == (expected_type));            \
        CHECK((token).value == (expected_value));          \
    } while (false)

TEST_CASE("test token operator << override") {
    Token tk = Token(TokenType::Keyword, "if");
    std::ostringstream os;
    os << tk;
    INFO("actual = " << os.str());
    REQUIRE(os.str() == "Token keyword Value if");
}

TEST_CASE("test cursor") {
    Source source("asddderf");
    Cursor<char> it(source.view());

    SECTION("next / peek / put_back") {
        REQUIRE(it.peek() == 'a');
        REQUIRE(it.next() == 'a');
        REQUIRE(it.next() == 's');
        REQUIRE(it.peek() == 'd');
        it.put_back();
        REQUIRE(it.peek() == 's');
        REQUIRE(it.next() == 's');
        REQUIRE(it.next() == 'd');
        REQUIRE(it.peek() == 'd');
    }

    SECTION("has") {
        Source source2("123");
        Cursor<char> it2(source2.view());
        REQUIRE(it2.has());
        REQUIRE(it2.next() == '1');
        REQUIRE(it2.has());
        REQUIRE(it2.next() == '2');
        REQUIRE(it2.has());
        REQUIRE(it2.next() == '3');
        REQUIRE_FALSE(it2.has());
        it2.put_back();
        REQUIRE(it2.has());
        REQUIRE(it2.next() == '3');
        REQUIRE_FALSE(it2.has());
    }
}

TEST_CASE("test alpha_helper") {
    {
        INFO("is_letter");
        REQUIRE_FALSE(is_letter('2'));
        REQUIRE(is_letter('a'));
        REQUIRE(is_letter('A'));
    }
    {
        INFO("is_literal");
        REQUIRE(is_literal('_'));
        REQUIRE(is_literal('A'));
        REQUIRE_FALSE(is_literal('2'));
    }
    {
        INFO("is_number");
        REQUIRE(is_number('7'));
        REQUIRE_FALSE(is_number('a'));
    }
    {
        INFO("is_operator");
        REQUIRE(is_operator('+'));
        REQUIRE(is_operator('*'));
        REQUIRE_FALSE(is_operator('a'));
    }
    {
        INFO("is_operator bitwise");
        REQUIRE(is_operator('&'));
        REQUIRE(is_operator('|'));
        REQUIRE(is_operator('^'));
        REQUIRE(is_operator('~'));
    }
}

TEST_CASE("test make_kw_or_var") {
    Source source("if a true");
    Cursor<char> it(source.view());

    Token tk = Lexer::make_kw_or_var(it);
    ASSERT_TOKEN(tk, TokenType::Keyword, "if");

    skip_space(it);
    Token tk2 = Lexer::make_kw_or_var(it);
    ASSERT_TOKEN(tk2, TokenType::Variable, "a");

    skip_space(it);
    Token tk3 = Lexer::make_kw_or_var(it);
    ASSERT_TOKEN(tk3, TokenType::Bool, "true");
}

TEST_CASE("test make_string") {
    Source s("'aabbc'\"bbc\"");
    Cursor<char> it(s.view());

    Token tk = Lexer::make_string(it);
    ASSERT_TOKEN(tk, TokenType::String, "aabbc");

    Token tk2 = Lexer::make_string(it);
    ASSERT_TOKEN(tk2, TokenType::String, "bbc");
}

TEST_CASE("test make_op") {
    auto expect_op = [](std::string_view input, std::string_view expected) {
        Source source{std::string(input)};
        Cursor<char> it(source.view());
        Token tk = Lexer::make_op(it);
        INFO("input = " << input << ", token = " << dump(tk));
        CHECK(tk.type == TokenType::Operator);
        CHECK(tk.value == expected);
        CHECK_FALSE(it.has());
    };

    SECTION("single-character operators") {
        const std::pair<std::string_view, std::string_view> cases[] = {
            {"+", "+"}, {"-", "-"}, {"*", "*"}, {"/", "/"}, {"%", "%"},
            {"=", "="}, {">", ">"}, {"<", "<"}, {"!", "!"},
            {"&", "&"}, {"|", "|"}, {"^", "^"}, {"~", "~"},
            {",", ","}, {";", ";"},
        };
        for (auto [input, expected] : cases) expect_op(input, expected);
    }

    SECTION("two-character operators") {
        const std::pair<std::string_view, std::string_view> cases[] = {
            {"++", "++"}, {"--", "--"},
            {"+=", "+="}, {"-=", "-="}, {"*=", "*="}, {"/=", "/="}, {"%=", "%="},
            {"==", "=="}, {"!=", "!="}, {">=", ">="}, {"<=", "<="},
            {"&&", "&&"}, {"||", "||"}, {"&=", "&="}, {"|=", "|="}, {"^=", "^="},
            {"<<", "<<"}, {">>", ">>"},
        };
        for (auto [input, expected] : cases) expect_op(input, expected);
    }

    SECTION("three-character operators") {
        expect_op("<<=", "<<=");
        expect_op(">>=", ">>=");
    }

    SECTION("does not consume the next character") {
        auto expect_prefix = [](std::string_view input,
                                std::string_view expected,
                                char next) {
            Source source{std::string(input)};
            Cursor<char> it(source.view());
            Token tk = Lexer::make_op(it);
            INFO("input = " << input << ", token = " << dump(tk));
            CHECK(tk.value == expected);
            REQUIRE(it.has());
            CHECK(it.peek() == next);
        };

        expect_prefix("+a", "+", 'a');
        expect_prefix("<a", "<", 'a');
        expect_prefix("&a", "&", 'a');
        expect_prefix("^a", "^", 'a');
        expect_prefix("~a", "~", 'a');
        expect_prefix("<<a", "<<", 'a');
        expect_prefix(">>a", ">>", 'a');
        expect_prefix("<<=a", "<<=", 'a');
        expect_prefix(">>=a", ">>=", 'a');
    }

    SECTION("invalid input throws") {
        Source source("@");
        Cursor<char> it(source.view());
        REQUIRE_THROWS_AS(Lexer::make_op(it), LexicalException);
    }

    SECTION("empty input throws") {
        Source source("");
        Cursor<char> it(source.view());
        REQUIRE_THROWS_AS(Lexer::make_op(it), LexicalException);
    }
}

TEST_CASE("test make_num") {
    auto expect_num = [](std::string_view input, TokenType type,
                         std::string_view expected) {
        Source source{std::string(input)};
        Cursor<char> it(source.view());
        Token tk = Lexer::make_num(it);
        INFO("input = " << input << ", token = " << dump(tk));
        CHECK(tk.type == type);
        CHECK(tk.value == expected);
        CHECK_FALSE(it.has());
    };

    auto expect_err = [](std::string_view input) {
        Source source{std::string(input)};
        Cursor<char> it(source.view());
        INFO("input = " << input);
        CHECK_THROWS_AS(Lexer::make_num(it), LexicalException);
    };

    // 只检查 token 和它后面的一个字符，用来确认结束状态没有吃掉终止符。
    auto expect_prefix = [](std::string_view input, TokenType type,
                            std::string_view expected, char next) {
        Source source{std::string(input)};
        Cursor<char> it(source.view());
        Token tk = Lexer::make_num(it);
        INFO("input = " << input << ", token = " << dump(tk));
        CHECK(tk.type == type);
        CHECK(tk.value == expected);
        REQUIRE(it.has());
        CHECK(it.peek() == next);
    };

    SECTION("integers") {
        expect_num("0", TokenType::Integer, "0");
        expect_num("5", TokenType::Integer, "5");
        expect_num("123", TokenType::Integer, "123");
        expect_num("1234567890", TokenType::Integer, "1234567890");
        // state 1 的 '0' 自环：前导零仍属于同一个整数
        expect_num("00", TokenType::Integer, "00");
        expect_num("007", TokenType::Integer, "007");
        expect_num("09", TokenType::Integer, "09");
        expect_num("0102", TokenType::Integer, "0102");
    }

    SECTION("floats") {
        expect_num("1.5", TokenType::Float, "1.5");
        expect_num("0.5", TokenType::Float, "0.5");
        expect_num("123.456", TokenType::Float, "123.456");
        // 4 --any--> float ：小数点后没有数字也算 float
        expect_num("1.", TokenType::Float, "1.");
        expect_num("0.", TokenType::Float, "0.");
        // 5 --0-9--> 20 ：以小数点开头也算 float
        expect_num(".5", TokenType::Float, ".5");
        expect_num(".123", TokenType::Float, ".123");
    }

    SECTION("signed numbers") {
        expect_num("-1", TokenType::Integer, "-1");
        expect_num("+1", TokenType::Integer, "+1");
        expect_num("-007", TokenType::Integer, "-007");
        expect_num("-1.5", TokenType::Float, "-1.5");
        expect_num("+1.5", TokenType::Float, "+1.5");
        expect_num("-.5", TokenType::Float, "-.5");
        expect_num("+.5", TokenType::Float, "+.5");
        expect_num("-1.", TokenType::Float, "-1.");
    }

    SECTION("does not consume the next character") {
        expect_prefix("123abc", TokenType::Integer, "123", 'a');
        expect_prefix("0+", TokenType::Integer, "0", '+');
        expect_prefix("007 ", TokenType::Integer, "007", ' ');
        expect_prefix("1.5;", TokenType::Float, "1.5", ';');
        expect_prefix("1.a", TokenType::Float, "1.", 'a');
        expect_prefix(".5)", TokenType::Float, ".5", ')');
        expect_prefix("-1.5;", TokenType::Float, "-1.5", ';');
        expect_prefix("1.5'", TokenType::Float, "1.5", '\'');
    }

    SECTION("can lex consecutive numbers") {
        Source source("1+2.5");
        Cursor<char> it(source.view());

        Token tk = Lexer::make_num(it);
        ASSERT_TOKEN(tk, TokenType::Integer, "1");
        REQUIRE(it.has());
        REQUIRE(it.peek() == '+');
        it.next();

        Token tk2 = Lexer::make_num(it);
        ASSERT_TOKEN(tk2, TokenType::Float, "2.5");
        CHECK_FALSE(it.has());
    }

    SECTION("invalid input throws") {
        // state 0：非法起始字符
        expect_err("a");
        expect_err("@");
        // state 3：符号后面既不是数字也不是 '.'
        expect_err("-");
        expect_err("+");
        expect_err("-a");
        expect_err("+@");
        expect_err("-.");
        // state 5：符号 + '.' 后面必须是数字
        expect_err(".");
        expect_err(".a");
        // state 4 / 20：数字里不允许出现第二个 '.'
        expect_err("1..2");
        expect_err("1.2.3");
        expect_err("-1.2.3");
    }

    SECTION("empty input throws") {
        expect_err("");
    }
}

