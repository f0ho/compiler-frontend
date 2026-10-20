#include<catch2/catch_test_macros.hpp>
#include "fa/lexer/token.h"
#include<iostream>
#include "fa/common/peek_iterator.h"
#include "fa/lexer/source.h"
#include<string_view>

TEST_CASE("test token operator << override"){
    fa::Token tk = fa::Token(fa::TokenType::Keyword, "if");
    std::cout << tk << std::endl;
}

TEST_CASE("test peek iterator"){
    fa::Source source = fa::Source("asddderf");
    std::string_view view = source.view();
    fa::PeekIterator it = fa::PeekIterator(view.begin(), view.end());
    REQUIRE(it.peek() == 'a');
    REQUIRE(it.next() == 'a');
    REQUIRE(it.next() == 's');
    REQUIRE(it.peek() == 'd');
    it.put_back();
    REQUIRE(it.peek() == 's');
    REQUIRE(it.next() == 's');
    std::cout << it.next() << " == d" << std::endl;
}

