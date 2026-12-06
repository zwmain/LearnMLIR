# Toy Language 词法分析器分析

> 来源：`src/toy/Ch1/include/toy/Lexer.h`
> 参考：`src/toy/Ch1/include/toy/Parser.h`

## 1. Token 类型表

| Token 枚举 | 字面值 | 类别 | 说明 |
|-------------|--------|------|------|
| `tok_semicolon` | `;` | 分隔符 | 语句结束 |
| `tok_parenthese_open` | `(` | 分隔符 | 表达式分组/函数调用参数 |
| `tok_parenthese_close` | `)` | 分隔符 | |
| `tok_bracket_open` | `{` | 分隔符 | 代码块开始 |
| `tok_bracket_close` | `}` | 分隔符 | 代码块结束 |
| `tok_sbracket_open` | `[` | 分隔符 | 张量字面量开始 |
| `tok_sbracket_close` | `]` | 分隔符 | 张量字面量结束 |
| `tok_return` | `return` | 关键字 | 返回值 |
| `tok_var` | `var` | 关键字 | 变量声明 |
| `tok_def` | `def` | 关键字 | 函数定义 |
| `tok_identifier` | — | 标识符 | `[a-zA-Z][a-zA-Z0-9_]*`（非关键字） |
| `tok_number` | — | 数值字面量 | `[0-9.]+` → `strtod` 解析为 `double` |
| `tok_eof` | EOF | 文件结束 | 输入流结束 |
| `<char>` | 任意字符 | 运算符/其他 | 不作为以上 token 时，返回字符 ASCII 值 |

## 2. 词法规则详解

### 2.1 空白
跳过所有 `isspace()` 字符（空格 `' '`、制表符 `'\t'`、换行符 `'\n'` 等）。

### 2.2 注释
- 以 `#` 开头
- 读取到行尾（`'\n'` 或 `'\r'`）或 EOF 为止
- 注释内容被完全丢弃
- 行尾后递归调用 `getTok()` 继续

### 2.3 标识符
- 起始字符：`[a-zA-Z]`（`isalpha()`）
- 后续字符：`[a-zA-Z0-9_]`（`isalnum()` 或 `'_'`）
- 完整匹配后，先查关键字表：
  - `"def"` → `tok_def`
  - `"var"` → `tok_var`
  - `"return"` → `tok_return`
  - 否则 → `tok_identifier`

### 2.4 数值字面量
- 起始字符：`[0-9.]`（`isdigit()` 或 `'.'`）
- 后续字符：`[0-9.]`
- 整串用 `strtod()` 解析为 `double` 类型
- 注意：`[0-9.]+` 会匹配 `.`、`..`、`1.2.3` 等非法格式，但词法阶段不验证合法性，由 `strtod` 确定解析结果

### 2.5 单字符 Token
任何未被以上规则匹配的字符，直接返回其 ASCII 值作为 Token。包括：
- 运算符：`+` `-` `*` `<` `>` `,`
- 类型标记：`<` `>`
- （Parser 中通过 `getTokPrecedence()` 区分运算符优先级，但不影响词法分析）

### 2.6 文件结束
读取到 EOF 时返回 `tok_eof`。

## 3. 运算符优先级（Parser 层）

定义在 `Parser.h:getTokPrecedence()`：

| 运算符 | 优先级 | 结合性 |
|--------|--------|--------|
| `*` | 40 | 左结合 |
| `+` `-` | 20 | 左结合 |

优先级越高，绑定越紧密。

## 4. 实现架构

```
Lexer（抽象基类）
  ├── getNextChar()  — 逐字符读取，管理行缓冲
  ├── getTok()       — 核心：识别下一个 Token
  └── getNextToken() — 驱动接口，返回下一个 Token

LexerBuffer（具体实现）
  └── readNextLine() — 从内存缓冲区逐行读取
```

- 使用单字符超前查看（`lastChar`）
- 基于 `getNextChar()` 返回的字符，通过 `getTok()` 进行状态判断
- 行缓冲由派生类 `LexerBuffer` 提供