#pragma once
#include<array>
#include<cstddef>
#include<cstdint>
#include<span>
#include<string_view>

namespace fa{

// 运算符表：整个工程里"有哪些运算符、二元优先级多少"的唯一事实来源。
// lexer 用它做最长匹配切 token，parser 用同一份数据查优先级，
// 所以新增运算符只改这里，不会出现"lexer 认识、parser 不认识"的漂移。

// 优先级：数值越大绑定越紧；kPrecNone 表示"不是二元运算符"。
// 用 -1 而不是 0，是为了让表的层号从 0 开始连续排（0 = 最松的赋值层），
// 避免为了占住 0 号位而留一行空层。
inline constexpr std::int8_t kPrecNone = -1;

// parser 递归的最松一层。
inline constexpr std::int8_t kPrecLowest = 0;

// 每一层的符号。行不等长，所以先各自成行，再拼成下面的二级嵌套表。
// 赋值
inline constexpr std::array<std::string_view, 11> kAssignOps{
    "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="};

// 逻辑
inline constexpr std::array<std::string_view, 1> kLogicalOrOps{"||"};
inline constexpr std::array<std::string_view, 1> kLogicalAndOps{"&&"};

// 位运算
inline constexpr std::array<std::string_view, 1> kBitOrOps{"|"};
inline constexpr std::array<std::string_view, 1> kBitXorOps{"^"};
inline constexpr std::array<std::string_view, 1> kBitAndOps{"&"};

// 比较
inline constexpr std::array<std::string_view, 2> kEqualityOps{"==", "!="};
inline constexpr std::array<std::string_view, 4> kRelationalOps{"<", ">", "<=", ">="};

// 移位、加减、乘除
inline constexpr std::array<std::string_view, 2> kShiftOps{"<<", ">>"};
inline constexpr std::array<std::string_view, 2> kAdditiveOps{"+", "-"};
inline constexpr std::array<std::string_view, 3> kMultiplicativeOps{"*", "/", "%"};

// 二级嵌套表：外层下标 = 优先级（越大越紧），内层 = 该层的全部符号。
// 优先级数值故意不写进表里 —— 它在表里的位置就是优先级，改层号即可，
// 不会出现"行下标是 10、行里却写着 9"这种不一致。
// 层号连续无空层：想插一层就整体往紧的方向挪，parser 的循环不用改。
inline constexpr std::array<std::span<const std::string_view>, 11> kPrecedenceTable{{
    kAssignOps,         // 0（最松）
    kLogicalOrOps,      // 1
    kLogicalAndOps,     // 2
    kBitOrOps,          // 3
    kBitXorOps,         // 4
    kBitAndOps,         // 5
    kEqualityOps,       // 6
    kRelationalOps,     // 7
    kShiftOps,          // 8
    kAdditiveOps,       // 9
    kMultiplicativeOps, // 10
}};

// 最高层号就是最后一行，由表算出来，加层不用手改。
inline constexpr std::int8_t kPrecHighest =
    static_cast<std::int8_t>(kPrecedenceTable.size() - 1);


// 一元运算符：lexer 也要能切出它们，但它们没有优先级，所以不进上面的优先级表。
inline constexpr std::array<std::string_view, 4> kUnaryOperators{"!", "~", "++", "--"};

// 表里最长的符号长度：lexer 最长匹配时据此决定最多回看几个字符。
inline constexpr std::size_t kMaxOperatorLength = []{
    std::size_t max = 0;
    for (const std::span<const std::string_view>& level : kPrecedenceTable){
        for (std::string_view symbol : level){
            if (symbol.size() > max) max = symbol.size();
        }
    }
    for (std::string_view symbol : kUnaryOperators){
        if (symbol.size() > max) max = symbol.size();
    }
    return max;
}();

// parser 的取层入口：越界（含 kPrecNone）返回空 span，调用方不用先判断层号。
[[nodiscard]] constexpr std::span<const std::string_view> operators_at(
    std::int8_t level) noexcept{
    if (level < kPrecLowest || level > kPrecHighest) return {};
    return kPrecedenceTable[static_cast<std::size_t>(level)];
}

// 二元优先级；kPrecNone 表示"不是二元运算符"，包括一元符号、分隔符、未知符号。
[[nodiscard]] constexpr std::int8_t precedence(std::string_view symbol) noexcept{
    for (std::size_t level = 0; level < kPrecedenceTable.size(); ++level){
        for (std::string_view candidate : kPrecedenceTable[level]){
            if (candidate == symbol) return static_cast<std::int8_t>(level);
        }
    }
    return kPrecNone;
}

[[nodiscard]] constexpr bool is_binary(std::string_view symbol) noexcept{
    return precedence(symbol) != kPrecNone;
}

// 是不是本语言的运算符（含一元）；lexer 靠它做最长匹配。
[[nodiscard]] constexpr bool is_operator_symbol(std::string_view symbol) noexcept{
    if (is_binary(symbol)) return true;
    for (std::string_view candidate : kUnaryOperators){
        if (candidate == symbol) return true;
    }
    return false;
}

// 能不能作前缀一元运算符：
//   1. 只作一元的符号（kUnaryOperators：! ~ ++ --），它们不在优先级表里；
//   2. + / - 这种既作二元又借用作前缀正负号的符号。
// 第 2 类不另写一份字面量表，直接取 kAdditiveOps，避免"表里改了这里忘改"。
[[nodiscard]] constexpr bool is_prefix_unary(std::string_view symbol) noexcept{
    for (std::string_view candidate : kUnaryOperators){
        if (candidate == symbol) return true;
    }
    for (std::string_view candidate : kAdditiveOps){
        if (candidate == symbol) return true;
    }
    return false;
}

}  // namespace fa
