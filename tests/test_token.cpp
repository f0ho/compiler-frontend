#include<sstream>
#include<string>

#include<catch2/catch_test_macros.hpp>

#include<fa/lexer/token.h>

using namespace fa;

namespace{

std::string dump_type(const TokenType& type) {
    std::ostringstream os;
    os << type;
    return os.str();
}

std::string dump(const Token& token) {
    std::ostringstream os;
    os << token;
    return os.str();
}

}  // namespace

TEST_CASE("token type prints as lower case name") {
    CHECK(dump_type(TokenType::Keyword) == "keyword");
    CHECK(dump_type(TokenType::String) == "string");
    CHECK(dump_type(TokenType::Variable) == "variable");
    CHECK(dump_type(TokenType::Operator) == "operator");
    CHECK(dump_type(TokenType::Bracket) == "bracket");
    CHECK(dump_type(TokenType::Bool) == "bool");
    CHECK(dump_type(TokenType::Float) == "float");
    CHECK(dump_type(TokenType::Integer) == "integer");
    CHECK(dump_type(TokenType::End) == "end");
}

TEST_CASE("token operator<< override") {
    Token token(TokenType::Keyword, "if");
    INFO("actual = " << dump(token));
    CHECK(dump(token) == "Token keyword Value if");
}

TEST_CASE("token predicates") {
    const Token variable(TokenType::Variable, "a");
    const Token integer(TokenType::Integer, "1");
    const Token keyword(TokenType::Keyword, "if");

    CHECK(variable.is_valuable());
    CHECK_FALSE(integer.is_valuable());

    CHECK(integer.is_scalar());
    CHECK_FALSE(keyword.is_scalar());
    CHECK_FALSE(variable.is_scalar());
}
