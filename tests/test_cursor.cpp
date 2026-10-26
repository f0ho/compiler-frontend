#include<limits>

#include<catch2/catch_test_macros.hpp>

#include<fa/common/cursor.h>
#include<fa/lexer/source.h>

using namespace fa;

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

    SECTION("out-of-range access throws") {
        Cursor<char> empty(std::span<const char>{});
        REQUIRE_FALSE(empty.has());
        REQUIRE_FALSE(empty.has(std::numeric_limits<std::size_t>::max()));
        CHECK_THROWS_AS(empty.peek(), std::out_of_range);
        CHECK_THROWS_AS(empty.next(), std::out_of_range);

        Source source3("1");
        Cursor<char> it3(source3.view());
        REQUIRE(it3.next() == '1');
        REQUIRE_FALSE(it3.has());
        CHECK_THROWS_AS(it3.peek(), std::out_of_range);
        CHECK_THROWS_AS(it3.next(), std::out_of_range);
    }
}
