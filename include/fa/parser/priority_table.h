#pragma once
#include<cstdint>
#include<string_view>

#include "fa/common/operator_table.h"

namespace fa{

// 二元运算符优先级查询。设计上只保留"优先级"一个维度：
//
// 1. 一元运算符（- ! ~ ++ --）不占优先级：parser 在 parse_unary 里递归处理，
//    不属于"两个操作数之间比大小"的问题。
// 2. 结合性不记，统一左结合：precedence climbing 里用 `>=` 比较，
//    a - b - c 自然解析成 (a-b)-c，正是想要的。
//    唯一代价是链式赋值 a = b = c 会解析成 (a=b)=c 而报错（左侧不是左值），
//    要写 a = (b = c)。哪天真要支持，才需要加一列 assoc 并把这个比较改成 `>`。
class PriorityTable{
public:
    // 0（kPrecNone）表示"不是二元运算符"：一元符号、标点、未知符号都返回 0。
    [[nodiscard]] static constexpr std::int8_t precedence(std::string_view symbol) noexcept{
        return binary_precedence(symbol);
    }

    [[nodiscard]] static constexpr bool is_binary(std::string_view symbol) noexcept{
        return binary_precedence(symbol) != kPrecNone;
    }
};

}  // namespace fa
