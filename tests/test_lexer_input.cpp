#include<span>
#include<limits>
#include<string>

#include<catch2/catch_test_macros.hpp>

#include<fa/lexer/lexical_exception.h>
#include<fa/lexer/lexer_input.h>

using namespace fa;

namespace{

std::span<const char> chars_of(const std::string& text){
    return std::span<const char>(text.data(), text.size());
}

}  // namespace

TEST_CASE("lexer input: peek / next / has") {
    const std::string text = "abc";
    LexerInput it(chars_of(text));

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

TEST_CASE("lexer input: tracks source location") {
    const std::string text = "a\nb";
    LexerInput it(chars_of(text));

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

TEST_CASE("lexer input: ptr / rest / position") {
    const std::string text = "abc";
    LexerInput it(chars_of(text));

    CHECK(it.ptr() == text.data());
    CHECK(it.position() == 0);
    CHECK(it.rest().size() == 3);

    CHECK(it.next() == 'a');
    CHECK(it.ptr() == text.data() + 1);
    CHECK(it.position() == 1);
    CHECK(it.rest().size() == 2);
    CHECK(it.rest()[0] == 'b');
}

TEST_CASE("lexer input: throws instead of reading past end") {
    const std::string text = "a";
    LexerInput it(chars_of(text));

    REQUIRE(it.has());
    REQUIRE(it.next() == 'a');
    REQUIRE_FALSE(it.has());
    // 巨大的 n 不能让 has 内部的加法溢出成 true。
    REQUIRE_FALSE(it.has(std::numeric_limits<std::size_t>::max()));

    CHECK_THROWS_AS(it.peek(), LexicalException);
    CHECK_THROWS_AS(it.peek(1), LexicalException);
    CHECK_THROWS_AS(it.next(), LexicalException);
}

TEST_CASE("lexer input: skips whitespace, line comments and block comments") {
    const std::string text = "  // line\n /* block\n */ a";
    LexerInput it(chars_of(text));

    it.skip_trivia();

    REQUIRE(it.has());
    CHECK(it.peek() == 'a');
    CHECK(it.location().line == 3);
    CHECK(it.location().column == 5);
}

TEST_CASE("lexer input: does not skip division") {
    const std::string text = "a / b";
    LexerInput it(chars_of(text));

    it.skip_trivia();
    CHECK(it.peek() == 'a');
}

TEST_CASE("lexer input: unterminated block comment carries its location") {
    const std::string text = "a\n/* abc";
    LexerInput it(chars_of(text));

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
