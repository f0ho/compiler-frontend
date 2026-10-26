#include<span>
#include<string>

#include<catch2/catch_test_macros.hpp>

#include<fa/lexer/lexical_exception.h>
#include<fa/lexer/peek_iterator.h>

using namespace fa;

namespace{

std::span<const char> chars_of(const std::string& text){
    return std::span<const char>(text.data(), text.size());
}

}  // namespace

TEST_CASE("peek iterator: peek / next / has") {
    const std::string text = "abc";
    PeekIterator it(chars_of(text));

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

TEST_CASE("peek iterator: tracks source location") {
    const std::string text = "a\nb";
    PeekIterator it(chars_of(text));

    CHECK(it.location().offset == 0);
    CHECK(it.location().line == 1);
    CHECK(it.location().column == 1);

    CHECK(it.next() == 'a');
    CHECK(it.location().column == 2);

    CHECK(it.next() == '\n');
    CHECK(it.location().line == 2);
    CHECK(it.location().column == 1);

    CHECK(it.next() == 'b');
    CHECK(it.location().line == 2);
    CHECK(it.location().column == 2);
}

TEST_CASE("peek iterator: checkpoint restores position and location") {
    const std::string text = "a\nb";
    PeekIterator it(chars_of(text));

    const PeekIterator::Checkpoint start = it.checkpoint();
    CHECK(it.next() == 'a');
    CHECK(it.next() == '\n');
    CHECK(it.location().line == 2);

    it.restore(start);
    CHECK(it.position() == 0);
    CHECK(it.location().line == 1);
    CHECK(it.location().column == 1);
    CHECK(it.peek() == 'a');
}

TEST_CASE("peek iterator: ptr / rest / position") {
    const std::string text = "abc";
    PeekIterator it(chars_of(text));

    CHECK(it.ptr() == text.data());
    CHECK(it.position() == 0);
    CHECK(it.rest().size() == 3);

    CHECK(it.next() == 'a');
    CHECK(it.ptr() == text.data() + 1);
    CHECK(it.position() == 1);
    CHECK(it.rest().size() == 2);
    CHECK(it.rest()[0] == 'b');
}

TEST_CASE("peek iterator: skips whitespace, line comments and block comments") {
    const std::string text = "  // line\n /* block\n */ a";
    PeekIterator it(chars_of(text));

    it.skip_trivia();

    REQUIRE(it.has());
    CHECK(it.peek() == 'a');
    CHECK(it.location().line == 3);
    CHECK(it.location().column == 5);
}

TEST_CASE("peek iterator: does not skip division") {
    const std::string text = "a / b";
    PeekIterator it(chars_of(text));

    it.skip_trivia();
    CHECK(it.peek() == 'a');
}

TEST_CASE("peek iterator: unterminated block comment carries its location") {
    const std::string text = "a\n/* abc";
    PeekIterator it(chars_of(text));

    CHECK(it.next() == 'a');
    try{
        it.skip_trivia();
        FAIL("expected LexicalException");
    } catch (const LexicalException& e){
        CHECK(e.message() == "unterminated block comment");
        CHECK(e.where().line == 2);
        CHECK(e.where().column == 1);
    }
}
