#include<span>
#include<vector>

#include<catch2/catch_test_macros.hpp>

#include<fa/common/peek_iterator.h>

using namespace fa;

TEST_CASE("peek iterator") {
    const std::vector<char> data{'a', 'b', 'c'};
    const std::span<const char> view{data};
    PeekIterator<char> it{view};

    SECTION("peek / next / has") {
        REQUIRE(it.has());
        REQUIRE(it.has(2));
        REQUIRE_FALSE(it.has(3));
        REQUIRE(it.peek() == 'a');
        REQUIRE(it.peek(1) == 'b');

        REQUIRE(it.next() == 'a');
        REQUIRE(it.next() == 'b');
        REQUIRE(it.peek() == 'c');
        REQUIRE_FALSE(it.has(1));
        REQUIRE(it.next() == 'c');
        REQUIRE_FALSE(it.has());
    }

    SECTION("put_back clamps at the beginning") {
        REQUIRE(it.next() == 'a');
        it.put_back();
        REQUIRE(it.peek() == 'a');
        it.put_back(99);
        REQUIRE(it.position() == 0);
        REQUIRE(it.peek() == 'a');
    }

    SECTION("checkpoint / restore") {
        const PeekIterator<char>::Checkpoint start = it.checkpoint();
        REQUIRE(it.next() == 'a');
        REQUIRE(it.next() == 'b');
        REQUIRE(it.position() == 2);

        it.restore(start);
        REQUIRE(it.position() == 0);
        REQUIRE(it.peek() == 'a');
    }

    SECTION("ptr / rest") {
        REQUIRE(it.ptr() == view.data());
        REQUIRE(it.rest().size() == 3);

        REQUIRE(it.next() == 'a');
        REQUIRE(it.ptr() == view.data() + 1);
        REQUIRE(it.rest().size() == 2);
        REQUIRE(it.rest()[0] == 'b');
    }
}
