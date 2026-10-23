#pragma once
#include<array>
#include<cstddef>
#include<cstdint>
#include<string_view>

namespace fa{

// 运算符表：整个工程里"有哪些运算符、各自什么优先级"的唯一事实来源。
// lexer 用它做最长匹配切 token，parser 用同一份数据查优先级，
// 所以新增运算符只改这里，不会出现"lexer 认识、parser 不认识"的漂移。

// 二元运算符的结合性；一元运算符天然右结合，不记录。
enum class Associativity : std::uint8_t { Left, Right };

// 优先级：数值越大绑定越紧，kPrecNone(0) 表示"该形态不存在"。
// 层级沿用 C 系语言，故意留空档（3、11、17…）方便以后插入新层级而不必重排。
inline constexpr std::int8_t kPrecNone = 0;            // 该形态不合法
inline constexpr std::int8_t kPrecComma = 1;           // ,
inline constexpr std::int8_t kPrecAssign = 2;          // = += -= ...（右结合）
inline constexpr std::int8_t kPrecLogicalOr = 4;       // ||
inline constexpr std::int8_t kPrecLogicalAnd = 5;      // &&
inline constexpr std::int8_t kPrecBitOr = 6;           // |
inline constexpr std::int8_t kPrecBitXor = 7;          // ^
inline constexpr std::int8_t kPrecBitAnd = 8;          // &
inline constexpr std::int8_t kPrecEquality = 9;        // == !=
inline constexpr std::int8_t kPrecRelational = 10;     // < > <= >=
inline constexpr std::int8_t kPrecShift = 11;          // << >>
inline constexpr std::int8_t kPrecAdditive = 12;       // + -
inline constexpr std::int8_t kPrecMultiplicative = 13; // * / %
inline constexpr std::int8_t kPrecPrefix = 14;         // 前缀一元 - + ! ~ ++ --
inline constexpr std::int8_t kPrecPostfix = 15;        // 后缀一元 ++ --
inline constexpr std::int8_t kPrecPrimary = 16;        // 字面量/变量/括号（parser 内部用）

// 一个运算符的静态属性。
// 同一个符号可以同时有二元和一元形态（如 '-'），所以三种形态分开记。
struct OperatorInfo{
    std::string_view symbol;
    std::int8_t binary = kPrecNone;
    std::int8_t prefix = kPrecNone;
    std::int8_t postfix = kPrecNone;
    Associativity associativity = Associativity::Left;  // 只对二元形态有意义
};

namespace detail{

// 下面几个工厂函数让表体只表达"是什么"，不用关心字段顺序。
[[nodiscard]] constexpr OperatorInfo binary_op(std::string_view symbol,
                                              std::int8_t precedence,
                                              Associativity associativity = Associativity::Left){
    return OperatorInfo{.symbol = symbol,
                        .binary = precedence,
                        .associativity = associativity};
}

[[nodiscard]] constexpr OperatorInfo prefix_op(std::string_view symbol){
    return OperatorInfo{.symbol = symbol, .prefix = kPrecPrefix};
}

// 既能当二元、也能当前缀一元（+ -）。
[[nodiscard]] constexpr OperatorInfo binary_and_prefix_op(std::string_view symbol,
                                                          std::int8_t binary_precedence){
    return OperatorInfo{.symbol = symbol,
                        .binary = binary_precedence,
                        .prefix = kPrecPrefix};
}

// 既能当前缀、也能当后缀（++ --）。
[[nodiscard]] constexpr OperatorInfo prefix_and_postfix_op(std::string_view symbol){
    return OperatorInfo{.symbol = symbol,
                        .prefix = kPrecPrefix,
                        .postfix = kPrecPostfix};
}

}  // namespace detail

// 注意：';' 是语句分隔符而不是表达式运算符，故意不在这里（lexer 单独处理）。
// lexer 用 kMaxOperatorLength 做"长优先"最长匹配，新增更长的符号（比如 4 字符的 ">>>="）
// 时 kMaxOperatorLength 会自动跟着变，不需要改 lexer。
inline constexpr std::array<OperatorInfo, 34> kOperatorTable{{
    detail::binary_op(",", kPrecComma),

    // 赋值：右结合，比逗号紧，比逻辑或松。
    detail::binary_op("=", kPrecAssign, Associativity::Right),
    detail::binary_op("+=", kPrecAssign, Associativity::Right),
    detail::binary_op("-=", kPrecAssign, Associativity::Right),
    detail::binary_op("*=", kPrecAssign, Associativity::Right),
    detail::binary_op("/=", kPrecAssign, Associativity::Right),
    detail::binary_op("%=", kPrecAssign, Associativity::Right),
    detail::binary_op("&=", kPrecAssign, Associativity::Right),
    detail::binary_op("|=", kPrecAssign, Associativity::Right),
    detail::binary_op("^=", kPrecAssign, Associativity::Right),
    detail::binary_op("<<=", kPrecAssign, Associativity::Right),
    detail::binary_op(">>=", kPrecAssign, Associativity::Right),

    detail::binary_op("||", kPrecLogicalOr),
    detail::binary_op("&&", kPrecLogicalAnd),
    detail::binary_op("|", kPrecBitOr),
    detail::binary_op("^", kPrecBitXor),
    detail::binary_op("&", kPrecBitAnd),
    detail::binary_op("==", kPrecEquality),
    detail::binary_op("!=", kPrecEquality),
    detail::binary_op("<", kPrecRelational),
    detail::binary_op(">", kPrecRelational),
    detail::binary_op("<=", kPrecRelational),
    detail::binary_op(">=", kPrecRelational),
    detail::binary_op("<<", kPrecShift),
    detail::binary_op(">>", kPrecShift),

    detail::binary_and_prefix_op("+", kPrecAdditive),
    detail::binary_and_prefix_op("-", kPrecAdditive),
    detail::binary_op("*", kPrecMultiplicative),
    detail::binary_op("/", kPrecMultiplicative),
    detail::binary_op("%", kPrecMultiplicative),

    detail::prefix_op("!"),
    detail::prefix_op("~"),
    detail::prefix_and_postfix_op("++"),
    detail::prefix_and_postfix_op("--"),
}};

// 表里最长的符号长度：lexer 最长匹配时据此决定最多回看几个字符。
inline constexpr std::size_t kMaxOperatorLength = []{
    std::size_t max = 0;
    for (const OperatorInfo& info : kOperatorTable){
        if (info.symbol.size() > max) max = info.symbol.size();
    }
    return max;
}();

// 查表；不是运算符时返回 nullptr。
// 34 条线性扫描，首字符不同的比较会立刻失败，够快；以后表变大再换成排序 + 二分。
[[nodiscard]] constexpr const OperatorInfo* find_operator(std::string_view symbol) noexcept{
    for (const OperatorInfo& info : kOperatorTable){
        if (info.symbol == symbol) return &info;
    }
    return nullptr;
}

[[nodiscard]] constexpr bool is_operator_symbol(std::string_view symbol) noexcept{
    return find_operator(symbol) != nullptr;
}

}  // namespace fa
