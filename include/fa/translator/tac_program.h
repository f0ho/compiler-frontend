#pragma once

#include<vector>
#include<memory>

#include<fa/translator/symbol.h>
#include<fa/translator/tac_instruction.h>


namespace fa{
    struct TacProgram{
        std::vector<std::unique_ptr<TacInstruction>> instructions;
        int labelCounter = 0;
        StaticSymbolTable table;


        public:
        void add(std::unique_ptr<TacInstruction> instruction){
            instructions.push_back(std::move(instruction));
        }

    };
}
