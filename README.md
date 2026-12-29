# fa

用 C++20 实现的一个小型语言的编译器前端：**词法分析 → 语法分析（优先级爬升）→ AST → 三地址码（TAC）**。

- 语言标准：C++20
- 构建：xmake（自动拉取 fmt、Catch2）
- 测试：Catch2，51 个用例 / 645 条断言

## 已实现

### 词法分析（`include/fa/lexer`）

- `Source` 持有源码文本，`LexerInput` 封装字符游标，`Lexer` 切分为 `Token` 流
- 识别关键字、标识符、十进制 / 十六进制整数、字符串、注释、运算符与括号
- 运算符表（`operator_table.h`）为单一数据源，按优先级分层
- `Token::value` 自己持有 `std::string`，不引用 `Source` 的 buffer，Token 可独立存活

### 语法分析（`include/fa/parser`）

- 表达式：precedence climbing，支持一元 / 二元运算与括号
- 语句：块、`if`、`for`、`while`、`break`、`continue`、`return`、变量声明与赋值、函数声明与调用
- AST（`ast_node.h`）：18 种节点类型；父节点用 `std::unique_ptr` 独占子节点，子节点保存 `parent` 反向指针；支持 `operator<<` 调试打印
- 错误：`ParserException` / `LexicalException` 带位置信息

### 三地址码生成（`include/fa/translator`，进行中）

- `SymbolTable`：符号创建、查找与临时变量（`t0`, `t1`, …）分配
- `TacInstruction` / `TacProgram`：三地址码指令表示与输出
- 已实现：赋值、变量声明、一元 / 二元表达式的 TAC 生成
- 待实现：`if` / `while` / `for` 的 label / goto 翻译，函数调用的 TAC

## 目录结构

```
include/fa/
  common/      cursor.h, operator_table.h       字符游标、运算符表
  lexer/       lexer.h, lexer_input.h, token.h, keywords.h, source.h, source_location.h, lexical_exception.h
  parser/      parser.h, parser_input.h, ast_node.h, parser_exception.h
  translator/  symbol.h, tac_instruction.h, tac_program.h, translator.h
src/
  lexer/       lexer.cpp, lexer_input.cpp, detail/ascii.h, detail/keywords...
  parser/      parser.cpp, parser_input.cpp
  translator/  translator.cpp
  main.cpp     解析一段示例源码并打印 AST
tests/         7 个测试文件（Catch2）
```

## 构建与运行

需要 [xmake](https://xmake.io) 与支持 C++20 的编译器（GCC 11+ / Clang 14+ / MSVC 19.3+）。

```bash
xmake build                      # 编译库和示例程序
xmake run fa                     # 跑 main.cpp 里的示例源码，打印 AST
xmake run compiler_tests         # 跑全部单测（51 个用例）
```

## 示例

`xmake run fa` 对下面这段源码的解析结果：

```c
fn add(int a, float b) float {
  while (i < 6) { print("123"); break; continue; }
  return a + b;
}
```

输出（节选）：

```
program
  fn
    variable add
    args
      type int
      variable a
      type float
      variable b
    type float
    block
      while
        binary_expr <
          variable i
          scalar 6
        block
          call print
            ...
```

## License

MIT，见 [LICENSE](LICENSE)。
