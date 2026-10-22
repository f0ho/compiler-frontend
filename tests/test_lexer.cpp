#include<sstream>
#include<string>
#include<string_view>
#include<vector>

#include<catch2/catch_test_macros.hpp>

#include<fa/lexer/lexer.h>
#include<fa/lexer/source.h>
#include<fa/lexer/source_location.h>
#include<fa/lexer/token.h>

using namespace fa;

namespace{

// 把 token 列表压成 "type:value type:value ..." 便于整体比较。
std::string dump_tokens(const std::vector<Token>& tokens) {
    std::ostringstream os;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (i != 0) os << ' ';
        os << tokens[i].type << ':' << tokens[i].value;
    }
    return os.str();
}

// Lexer 必须在 token 使用期间存活，所以整个流程放在函数内部。
std::string lex_to_string(std::string_view input) {
    Lexer lexer{Source{std::string(input)}};
    const std::vector<Token> tokens = lexer.tokenize();
    return dump_tokens(tokens);
}

// 没有抛异常时返回空串。
std::string lex_error(std::string_view input) {
    Lexer lexer{Source{std::string(input)}};
    try {
        [[maybe_unused]] const std::vector<Token> tokens = lexer.tokenize();
    } catch (const LexicalException& e) {
        return e.message();
    }
    return {};
}

SourceLocation lex_error_location(std::string_view input) {
    Lexer lexer{Source{std::string(input)}};
    try {
        [[maybe_unused]] const std::vector<Token> tokens = lexer.tokenize();
    } catch (const LexicalException& e) {
        return e.where();
    }
    FAIL("expected LexicalException");
    return {};
}

}  // namespace

TEST_CASE("lexer: identifiers, keywords and bools") {
    CHECK(lex_to_string("if a true false else") ==
          "keyword:if variable:a bool:true bool:false keyword:else");
    CHECK(lex_to_string("_x x A_") == "variable:_x variable:x variable:A_");
    CHECK(lex_to_string("var a = 1;") ==
          "keyword:var variable:a operator:= integer:1 operator:;");
}

TEST_CASE("lexer: strings") {
    CHECK(lex_to_string("'aabbc'") == "string:aabbc");
    CHECK(lex_to_string("\"bbc\"") == "string:bbc");
    CHECK(lex_to_string("''") == "string:");
    CHECK(lex_to_string("var s = 'hi';") ==
          "keyword:var variable:s operator:= string:hi operator:;");

    SECTION("unterminated string") {
        CHECK(lex_error("'abc") == "unterminated string literal");
        const SourceLocation where = lex_error_location("'abc");
        CHECK(where.line == 1);
        CHECK(where.column == 1);
        CHECK(where.offset == 0);
    }
}

TEST_CASE("lexer: operators") {
    SECTION("single character") {
        CHECK(lex_to_string("~ + - * / % = > < ! & | ^ , ;") ==
              "operator:~ operator:+ operator:- operator:* operator:/ operator:% "
              "operator:= operator:> operator:< operator:! operator:& operator:| "
              "operator:^ operator:, operator:;");
    }

    SECTION("two characters") {
        CHECK(lex_to_string("++ -- += -= *= /= %= == != >= <= && || &= |= ^= << >>") ==
              "operator:++ operator:-- operator:+= operator:-= operator:*= operator:/= "
              "operator:%= operator:== operator:!= operator:>= operator:<= operator:&& "
              "operator:|| operator:&= operator:|= operator:^= operator:<< operator:>>");
    }

    SECTION("three characters") {
        CHECK(lex_to_string("<<= >>=") == "operator:<<= operator:>>=");
    }

    SECTION("longest match does not swallow the next token") {
        CHECK(lex_to_string("+a") == "operator:+ variable:a");
        CHECK(lex_to_string("&a") == "operator:& variable:a");
        CHECK(lex_to_string("^a") == "operator:^ variable:a");
        CHECK(lex_to_string("<<a") == "operator:<< variable:a");
        CHECK(lex_to_string(">>a") == "operator:>> variable:a");
        CHECK(lex_to_string("<<=a") == "operator:<<= variable:a");
        CHECK(lex_to_string(">>=a") == "operator:>>= variable:a");
    }

    SECTION("invalid character") {
        CHECK(lex_error("@") == "unexpected character '@'");
        CHECK(lex_error("a #") == "unexpected character '#'");
    }
}

TEST_CASE("lexer: numbers") {
    SECTION("integers") {
        CHECK(lex_to_string("0 5 123 1234567890") ==
              "integer:0 integer:5 integer:123 integer:1234567890");
        // 前导零仍然属于同一个整数
        CHECK(lex_to_string("00 007 09 0102") ==
              "integer:00 integer:007 integer:09 integer:0102");
    }

    SECTION("floats") {
        CHECK(lex_to_string("1.5 0.5 123.456") == "float:1.5 float:0.5 float:123.456");
        // 小数点后没有数字也算 float
        CHECK(lex_to_string("1. 0.") == "float:1. float:0.");
        // 以小数点开头也算 float
        CHECK(lex_to_string(".5 .123") == "float:.5 float:.123");
    }

    SECTION("signed numbers") {
        // 文件开头（需要操作数的位置）符号属于字面量
        CHECK(lex_to_string("-1") == "integer:-1");
        CHECK(lex_to_string("+1") == "integer:+1");
        CHECK(lex_to_string("-007") == "integer:-007");
        CHECK(lex_to_string("-1.5") == "float:-1.5");
        CHECK(lex_to_string("+1.5") == "float:+1.5");
        CHECK(lex_to_string("-.5") == "float:-.5");
        CHECK(lex_to_string("+.5") == "float:+.5");
        CHECK(lex_to_string("-1.") == "float:-1.");
    }

    SECTION("sign only belongs to the literal where an operand is expected") {
        CHECK(lex_to_string("1-2") == "integer:1 operator:- integer:2");
        CHECK(lex_to_string("1 + -2") == "integer:1 operator:+ integer:-2");
        CHECK(lex_to_string("1--2") == "integer:1 operator:-- integer:2");
        CHECK(lex_to_string("1*-2") == "integer:1 operator:* integer:-2");
        CHECK(lex_to_string("a = -.5") == "variable:a operator:= float:-.5");
        // 符号后面不是数字时不并入字面量
        CHECK(lex_to_string("-a") == "operator:- variable:a");
    }

    SECTION("does not consume the next token") {
        CHECK(lex_to_string("123abc") == "integer:123 variable:abc");
        CHECK(lex_to_string("0+") == "integer:0 operator:+");
        CHECK(lex_to_string("1.5;") == "float:1.5 operator:;");
        CHECK(lex_to_string("1.a") == "float:1. variable:a");
    }

    SECTION("invalid numbers") {
        CHECK(lex_error("1..2") == "unexpected second '.' in number");
        CHECK(lex_error("1.2.3") == "unexpected second '.' in number");
        CHECK(lex_error(".a") == "unexpected character '.'");
    }
}

TEST_CASE("lexer: next and end of input") {
    Lexer lexer{Source{"  if  "}};
    CHECK_FALSE(lexer.at_end());

    auto token = lexer.next();
    REQUIRE(token.has_value());
    CHECK(token->type == TokenType::Keyword);
    CHECK(token->value == "if");

    CHECK(lexer.at_end());
    CHECK_FALSE(lexer.next().has_value());
    CHECK_FALSE(lexer.next().has_value());

    SECTION("empty input") {
        Lexer empty{Source{""}};
        CHECK(empty.at_end());
        CHECK_FALSE(empty.next().has_value());
    }
}

TEST_CASE("lexer: movable") {
    auto build = [](std::string text) { return Lexer{Source{std::move(text)}}; };

    Lexer lexer = build("var x = 1;");
    CHECK(dump_tokens(lexer.tokenize()) ==
          "keyword:var variable:x operator:= integer:1 operator:;");
}

TEST_CASE("lexer: error carries the source location") {
    const SourceLocation first = lex_error_location("var a = @;");
    CHECK(first.line == 1);
    CHECK(first.column == 9);
    CHECK(first.offset == 8);

    const SourceLocation second = lex_error_location("var a = 1;\nvar b = @;");
    CHECK(second.line == 2);
    CHECK(second.column == 9);
    CHECK(second.offset == 19);
}
