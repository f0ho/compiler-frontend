#pragma once
#include<cstdint>
#include<string_view>

#include "fa/common/operator_table.h"

namespace fa{

// 一元运算符出现在操作数的哪一侧。
enum class OperatorForm{ Binary, Prefix, Postfix };

// 逻辑：表达式优先级表的查询接口。
// 数据本体是 operator_table.h 里的编译期常量表，这里只做索引、不持有任何状态，
// 所以成员函数全是 static constexpr —— parser 里能查，测试里也能编译期断言。
class PriorityTable{
public:
    // 查不到（不是本语言的运算符）返回 nullptr。
    [[nodiscard]] static constexpr const OperatorInfo* find(std::string_view symbol) noexcept{
        return find_operator(symbol);
    }

    // 该符号在该形态下的优先级；kPrecNone(0) 表示"这个形态不合法"。
    // 例："-" 的 Binary / Prefix 都合法，Postfix 不合法；"!" 只有 Prefix 合法。
    [[nodiscard]] static constexpr std::int8_t precedence(std::string_view symbol,
                                                          OperatorForm form) noexcept{
        const OperatorInfo* info = find_operator(symbol);
        if (info == nullptr) return kPrecNone;

        switch (form){
            case OperatorForm::Binary: return info->binary;
            case OperatorForm::Prefix: return info->prefix;
            case OperatorForm::Postfix: return info->postfix;
        }
        return kPrecNone;
    }

    [[nodiscard]] static constexpr bool supports(std::string_view symbol,
                                                 OperatorForm form) noexcept{
        return precedence(symbol, form) != kPrecNone;
    }

    // 二元形态是否右结合（"=" 与复合赋值）；非二元符号返回 false。
    [[nodiscard]] static constexpr bool is_right_associative(std::string_view symbol) noexcept{
        const OperatorInfo* info = find_operator(symbol);
        if (info == nullptr || info->binary == kPrecNone) return false;
        return info->associativity == Associativity::Right;
    }
};

}  // namespace fa
