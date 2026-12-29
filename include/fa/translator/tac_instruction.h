#pragma once

#include<string>
#include<utility>

#include<fa/translator/symbol.h>

namespace fa{

enum class TacInstructionType {
    KAssign,
    KGoto,
    KIf,
    KLabel,
    KCall,
    KReturn,
    KSp,
    KParam
};

class TacInstruction{

    std::string _op;
    std::optional<Symbol> _arg1, _arg2;
    Symbol _result;
    TacInstructionType _type;


    public:

    // 初始化顺序必须与成员声明顺序一致（_op 在 _arg1/_arg2 之前声明），否则触发 -Wreorder。
    TacInstruction(std::optional<Symbol> arg1, std::optional<Symbol> arg2, std::string op,
                   TacInstructionType type, Symbol result)
        : _op(std::move(op)),
          _arg1(std::move(arg1)),
          _arg2(std::move(arg2)),
          _result(std::move(result)),
          _type(type){}


};
}
