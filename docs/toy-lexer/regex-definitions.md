# Toy Language 词法正则表达式定义

## 1. Token 级别正则

| Token | 正则表达式 | 说明 |
|-------|-----------|------|
| 空白 | `[ \t\n\r\f\v]+` | 跳过 |
| 注释 | `#.*` | 丢弃（匹配到行尾） |
| 关键字 `def` | `def` | 标识符子集，优先匹配 |
| 关键字 `var` | `var` | |
| 关键字 `return` | `return` | |
| 标识符 | `[a-zA-Z][a-zA-Z0-9_]*` | 排除关键字 |
| 数值 | `[0-9.]+` | 由 `strtod` 解析 |
| `;` | `;` | |
| `(` | `\(` | |
| `)` | `\)` | |
| `{` | `\{` | |
| `}` | `\}` | |
| `[` | `\[` | |
| `]` | `\]` | |
| 运算符 | `[+\-*<>,]` | 单字符，Parser 层次区分 |

## 2. 组合正则（按优先级顺序）

```
LexerRule:
    Whitespace  → skip
    Comment     → skip
    Keyword     → {def, var, return}
    Identifier  → [a-zA-Z][a-zA-Z0-9_]*
    Number      → [0-9.]+
    Punctuation → [;(){}[\]+\-*<>,]
    AnyChar     → .
```

## 3. 注释形式

```
Comment ::= '#' [^\n\r]*
```

## 4. 完整 Lex/Flex 规范

```flex
%{
#include "toy/Lexer.h"
%}

%%

[ \t\n\r\f\v]+          { /* skip whitespace */ }

"#"                     { /* skip comment */
                          char c;
                          do { c = input(); } while (c != '\n' && c != '\r' && c != EOF);
                          if (c != EOF) unput(c);
                        }

"def"                   { return tok_def; }
"var"                   { return tok_var; }
"return"                { return tok_return; }

[a-zA-Z][a-zA-Z0-9_]*  { return tok_identifier; }
[0-9.]+                 { return tok_number; }

[;(){}[\]+\-*<>,]       { return yytext[0]; }

.                       { return yytext[0]; }

<<EOF>>                 { return tok_eof; }

%%
```

## 5. 语法上下文（EBNF）

为完整理解，给出 Toy 语言的语法上下文（基于 Parser.h 反推）：

```
module       ::= definition*

definition   ::= prototype block
prototype    ::= def identifier '(' identifier_list ')'
identifier_list ::= identifier (',' identifier)*

block        ::= '{' expression_list '}'
expression_list ::= expression (';' expression)* ';'?

expression   ::= primary binop_rhs
primary      ::= identifier_expr | number_expr | paren_expr
               | tensor_literal | ';' | '}'

identifier_expr ::= identifier ('(' expr_list ')')?

number_expr ::= number

paren_expr  ::= '(' expression ')'

tensor_literal ::= '[' value_list ']'
value_list  ::= (number | tensor_literal) (',' (number | tensor_literal))*

binop_rhs   ::= (('+' | '-' | '*') primary)*

type        ::= '<' shape_list '>'
shape_list  ::= number (',' number)*

var_decl    ::= var identifier type? '=' expression
return_stmt ::= return expression?
```