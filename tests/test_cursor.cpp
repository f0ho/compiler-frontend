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
}
