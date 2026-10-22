#include<catch2/catch_test_macros.hpp>

#include<lexer/detail/ascii.h>

using namespace fa::detail;

TEST_CASE("test is_letter") {
    REQUIRE_FALSE(is_letter('2'));
    REQUIRE(is_letter('a'));
    REQUIRE(is_letter('A'));
}

TEST_CASE("test is_number") {
    REQUIRE(is_number('7'));
    REQUIRE_FALSE(is_number('a'));
}

TEST_CASE("test is_literal") {
    REQUIRE(is_literal('_'));
    REQUIRE(is_literal('A'));
    REQUIRE_FALSE(is_literal('2'));
}

TEST_CASE("test is_operator") {
    REQUIRE(is_operator('+'));
    REQUIRE(is_operator('*'));
    REQUIRE_FALSE(is_operator('a'));

    SECTION("bitwise") {
        REQUIRE(is_operator('&'));
        REQUIRE(is_operator('|'));
        REQUIRE(is_operator('^'));
        REQUIRE(is_operator('~'));
    }
}
