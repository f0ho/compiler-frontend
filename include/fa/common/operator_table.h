#pragma once
#include<array>
#include<cstddef>
#include<cstdint>
#include<string_view>

namespace fa{

// 运算符表：整个工程里"有哪些运算符、二元优先级多少"的唯一事实来源。
// lexer 用它做最长匹配切 token，parser 用同一份数据查优先级，
// 所以新增运算符只改这里，不会出现"lexer 认识、parser 不认识"的漂移。
//
// 设计上只保留"优先级"一个维度：
//   1. 一元运算符（- ! ~ ++ --）不占优先级，由 parser 的 parse_unary 递归处理；
//   2. 不记结合性，统一左结合：precedence climbing 里用 `>=` 比较，
//      a - b - c 自然解析成 (a-b)-c。代价是链式赋值要写 a = (b = c)，
//      哪天真要支持，才需要加一列 assoc 并把比较改成 `>`。

// 优先级：数值越大绑定越紧，0 表示"不是二元运算符"。
inline constexpr std::int8_t kPrecNone = 0;

// 只记两个字段：符号 + 二元优先级。
struct OperatorInfo{
    std::string_view symbol;
    std::int8_t precedence = kPrecNone;
};

// 注意：';' 是语句分隔符、不是表达式运算符，故意不在这里（lexer 单独处理）。
// lexer 用 kMaxOperatorLength 做"长优先"最长匹配，加更长的符号时这个值自动跟着变。
inline constexpr std::array<OperatorInfo, 34> kOperatorTable{{
    // 1：逗号（最低）
    {",", 1},

    // 2：赋值
    {"=", 2}, {"+=", 2}, {"-=", 2}, {"*=", 2}, {"/=", 2}, {"%=", 2},
    {"&=", 2}, {"|=", 2}, {"^=", 2}, {"<<=", 2}, {">>=", 2},

    // 4-5：逻辑
    {"||", 4}, {"&&", 5},

    // 6-8：位运算
    {"|", 6}, {"^", 7}, {"&", 8},

    // 9-10：比较（同级的按顺序写在一次里）
    {"==", 9}, {"!=", 9},
    {"<", 10}, {">", 10}, {"<=", 10}, {">=", 10},

    // 11-13：移位、加减、乘除
    {"<<", 11}, {">>", 11},
    {"+", 12}, {"-", 12},
    {"*", 13}, {"/", 13}, {"%", 13},

    // 0：一元运算符，放进来只为让 lexer 能切出 token，不参与优先级比较
    {"!", 0}, {"~", 0}, {"++", 0}, {"--", 0},
}};

// 表里最长的符号长度：lexer 最长匹配时据此决定最多回看几个字符。
inline constexpr std::size_t kMaxOperatorLength = []{
    std::size_t max = 0;
    for (const OperatorInfo& info : kOperatorTable){
        if (info.symbol.size() > max) max = info.symbol.size();
    }
    return max;
}();

// 查表；不是本语言的运算符时返回 nullptr。
// 34 条线性扫描，首字符不同的比较会立刻失败，够快；以后表变大再换排序 + 二分。
[[nodiscard]] constexpr const OperatorInfo* find_operator(std::string_view symbol) noexcept{
    for (const OperatorInfo& info : kOperatorTable){
        if (info.symbol == symbol) return &info;
    }
    return nullptr;
}

[[nodiscard]] constexpr bool is_operator_symbol(std::string_view symbol) noexcept{
    return find_operator(symbol) != nullptr;
}

// 二元优先级；0（kPrecNone）表示"不是二元运算符"，包括一元符号、标点、未知符号。
[[nodiscard]] constexpr std::int8_t precedence(std::string_view symbol) noexcept{
    const OperatorInfo* info = find_operator(symbol);
    return info == nullptr ? kPrecNone : info->precedence;
}

[[nodiscard]] constexpr bool is_binary(std::string_view symbol) noexcept{
    return precedence(symbol) != kPrecNone;
}

}  // namespace fa
