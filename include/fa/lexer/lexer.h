#pragma once
#include "fa/common/cursor.h"
#include "fa/lexer/lexical_exception.h"
#include "fa/lexer/source.h"
#include "fa/lexer/token.h"

namespace fa{

// 词法分析：把 Cursor 当前位置的词素做成 Token。
class Lexer{
public:
    static Token make_kw_or_var(Cursor<char>& it);
    static Token make_string(Cursor<char>& it);
    static Token make_op(Cursor<char>& it);
    static Token make_num(Cursor<char>& it);
};
}
