#pragma once

#include<string>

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

    std::string _arg1, _arg2, _op;
    Symbol _result;
    TacInstructionType _type;


    public:

    TacInstruction(std::string arg1, std::string arg2, std::string op, TacInstructionType type, Symbol result) : _arg1(arg1), _arg2(arg2), _op(op), _result(result), _type(type){}


};
}
