//===- AST.cpp - 用于打印 Toy 语言 AST 的辅助实现 --------------------------===//
//
// 本文件是 LLVM 项目的一部分，遵循 Apache License v2.0 与 LLVM 异常条款。
// 详见 https://llvm.org/LICENSE.txt 获取许可信息。
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// 本文件实现了 Toy 语言抽象语法树（AST）的打印转储（dump）功能，
// 常用于前端解析调试，直观检查语法树节点层级与源码位置。
//
//===----------------------------------------------------------------------===//

#include "toy/AST.h"

#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/Twine.h"
#include "llvm/ADT/TypeSwitch.h"
#include "llvm/Support/Casting.h"
#include "llvm/Support/raw_ostream.h"
#include <string>

using namespace toy;

namespace { // 匿名命名空间：将辅助类/函数限制在当前 .cpp 翻译单元内，避免符号冲突

// RAII 辅助结构体：在遍历 AST 进入子节点时自动增加缩进，离开当前作用域（析构时）自动减少缩进。
// 新手提示：即使中间有提前 return 或异常，析构函数也会自动执行，缩进不容易错乱。
struct Indent {
  Indent(int &level) : level(level) { ++level; }
  ~Indent() { --level; }
  int &level; // 持有外部缩进层数的引用，修改它会直接影响调用方的 curIndent
};

/// 辅助类：实现 AST 树的递归遍历，并在遍历过程中打印各个节点。
/// 唯一的成员状态就是当前的缩进层级（curIndent）。
class ASTDumper {
public:
  void dump(ModuleAST *node);

private:
  // 针对不同 AST 节点与类型信息的重载打印方法
  void dump(const VarType &type);
  void dump(VarDeclExprAST *varDecl);
  void dump(ExprAST *expr);
  void dump(ExprASTList *exprList);
  void dump(NumberExprAST *num);
  void dump(LiteralExprAST *node);
  void dump(VariableExprAST *node);
  void dump(ReturnExprAST *node);
  void dump(BinaryExprAST *node);
  void dump(CallExprAST *node);
  void dump(PrintExprAST *node);
  void dump(PrototypeAST *node);
  void dump(FunctionAST *node);

  // 实际按当前缩进层级打印空格（每级 2 个空格）
  void indent() {
    for (int i = 0; i < curIndent; i++)
      llvm::errs() << "  ";
  }
  int curIndent = 0; // 当前缩进深度，顶层为 0
};

} // namespace

/// 返回任意 AST 节点的格式化源码位置字符串，格式如：@文件路径:行号:列号
template <typename T>
static std::string loc(T *node) {
  const auto &loc = node->loc();
  // llvm::Twine 用于高效拼接字符串，避免中间产生多个临时 std::string；最后调用 .str() 转成 std::string
  return (llvm::Twine("@") + *loc.file + ":" + llvm::Twine(loc.line) + ":" +
          llvm::Twine(loc.col))
      .str();
}

// 辅助宏：创建一个局部 Indent 对象来提升缩进层级，并在当前作用域结束时自动回退；
// 同时立刻调用 indent() 打印当前行的前导缩进空格。
// 新手提示：注意这里定义了一个局部变量 level_，同一作用域内不要重复写两次 INDENT()，否则会重名报错。
#define INDENT()                                                               \
  Indent level_(curIndent);                                                    \
  indent();

/// 使用 LLVM RTTI 将基类表达式指针 ExprAST* 分发到对应的具体子类 dump 重载
void ASTDumper::dump(ExprAST *expr) {
  llvm::TypeSwitch<ExprAST *>(expr)
      // 按具体子类型匹配并调用对应的 this->dump(node)
      .Case<BinaryExprAST, CallExprAST, LiteralExprAST, NumberExprAST,
            PrintExprAST, ReturnExprAST, VarDeclExprAST, VariableExprAST>(
          [&](auto *node) { this->dump(node); })
      .Default([&](ExprAST *) {
        // 未匹配到任何已知子类时的兜底输出，便于排查新增节点遗漏分支的问题
        INDENT();
        llvm::errs() << "<unknown Expr, kind " << expr->getKind() << ">\n";
      });
}

/// 打印变量声明：输出变量名、类型（形状）、源码位置，然后递归打印初始值表达式
void ASTDumper::dump(VarDeclExprAST *varDecl) {
  INDENT();
  llvm::errs() << "VarDecl " << varDecl->getName();
  dump(varDecl->getType());
  llvm::errs() << " " << loc(varDecl) << "\n";
  dump(varDecl->getInitVal());
}

/// 打印一个“块”（Block），即一组顺序执行的语句/表达式列表
void ASTDumper::dump(ExprASTList *exprList) {
  INDENT();
  llvm::errs() << "Block {\n";
  // 块内元素打印时，由于上面 INDENT() 已把 curIndent 加 1，子节点会自动多缩进一层
  for (auto &expr : *exprList)
    dump(expr.get());
  indent();
  llvm::errs() << "} // Block\n";
}

/// 打印数字字面量：直接输出数值和源码位置
void ASTDumper::dump(NumberExprAST *num) {
  INDENT();
  llvm::errs() << num->getValue() << " " << loc(num) << "\n";
}

/// 递归打印字面量辅助函数：用于处理嵌套数组，例如：
///    [ [ 1, 2 ], [ 3, 4 ] ]
/// 打印时会在每一层标出维度，例如：
///    <2,2>[<2>[ 1, 2 ], <2>[ 3, 4 ] ]
static void printLitHelper(ExprAST *litOrNum) {
  // 字面量内部元素可能是单个数字（NumberExprAST），也可能是嵌套的子字面量（LiteralExprAST）
  // dyn_cast：安全向下转型，若不是 NumberExprAST 则返回 nullptr
  if (auto *num = llvm::dyn_cast<NumberExprAST>(litOrNum)) {
    llvm::errs() << num->getValue();
    return;
  }
  // cast：断言/确信 litOrNum 一定是 LiteralExprAST 并强转（类型不符会在调试期触发断言失败）
  auto *literal = llvm::cast<LiteralExprAST>(litOrNum);

  // 先打印当前层字面量的维度信息，如 <2,2>
  llvm::errs() << "<";
  // llvm::interleaveComma：用逗号分隔打印区间/容器里的元素，省去手写首尾逗号判断的样板代码
  llvm::interleaveComma(literal->getDims(), llvm::errs());
  llvm::errs() << ">";

  // 再打印方括号内的元素，对每个子元素递归调用 printLitHelper
  llvm::errs() << "[ ";
  llvm::interleaveComma(literal->getValues(), llvm::errs(),
                        [&](auto &elt) { printLitHelper(elt.get()); });
  llvm::errs() << "]";
}

/// 打印字面量节点，具体递归逻辑见上方 printLitHelper
void ASTDumper::dump(LiteralExprAST *node) {
  INDENT();
  llvm::errs() << "Literal: ";
  printLitHelper(node);
  llvm::errs() << " " << loc(node) << "\n";
}

/// 打印变量引用节点（仅打印变量名与位置）
void ASTDumper::dump(VariableExprAST *node) {
  INDENT();
  llvm::errs() << "var: " << node->getName() << " " << loc(node) << "\n";
}

/// 打印 return 语句：输出 Return 及其可选的返回值表达式
void ASTDumper::dump(ReturnExprAST *node) {
  INDENT();
  llvm::errs() << "Return\n";
  if (node->getExpr().has_value())
    return dump(*node->getExpr()); // 有返回值表达式时，递归打印该表达式
  {
    // 无返回值（空 return;）时打印 (void)
    INDENT();
    llvm::errs() << "(void)\n";
  }
}

/// 打印二元运算节点：先打印运算符和位置，再递归打印左操作数（LHS）和右操作数（RHS）
void ASTDumper::dump(BinaryExprAST *node) {
  INDENT();
  llvm::errs() << "BinOp: " << node->getOp() << " " << loc(node) << "\n";
  dump(node->getLHS());
  dump(node->getRHS());
}

/// 打印函数调用表达式：先打印被调用函数名和位置，再逐个递归打印实参列表
void ASTDumper::dump(CallExprAST *node) {
  INDENT();
  llvm::errs() << "Call '" << node->getCallee() << "' [ " << loc(node) << "\n";
  for (auto &arg : node->getArgs())
    dump(arg.get());
  indent();
  llvm::errs() << "]\n";
}

/// 打印内置 print 调用：先打印 Print 标记和位置，再递归打印被打印的参数表达式
void ASTDumper::dump(PrintExprAST *node) {
  INDENT();
  llvm::errs() << "Print [ " << loc(node) << "\n";
  dump(node->getArg());
  indent();
  llvm::errs() << "]\n";
}

/// 打印变量类型：目前仅将形状（shape）打印在 '<' 和 '>' 之间，例如 <2,3>
void ASTDumper::dump(const VarType &type) {
  llvm::errs() << "<";
  llvm::interleaveComma(type.shape, llvm::errs());
  llvm::errs() << ">";
}

/// 打印函数原型（签名）：先打印函数名和位置，再打印形参名称列表
void ASTDumper::dump(PrototypeAST *node) {
  INDENT();
  llvm::errs() << "Proto '" << node->getName() << "' " << loc(node) << "\n";
  indent();
  llvm::errs() << "Params: [";
  llvm::interleaveComma(node->getArgs(), llvm::errs(),
                        [](auto &arg) { llvm::errs() << arg->getName(); });
  llvm::errs() << "]\n";
}

/// 打印完整函数定义：先打印函数原型（Prototype），再打印函数体（Body）
void ASTDumper::dump(FunctionAST *node) {
  INDENT();
  llvm::errs() << "Function \n";
  dump(node->getProto());
  dump(node->getBody());
}

/// 打印整个模块：遍历模块内的所有函数并按顺序打印
void ASTDumper::dump(ModuleAST *node) {
  INDENT();
  llvm::errs() << "Module:\n";
  for (auto &f : *node)
    dump(&f);
}

namespace toy {

// 对外暴露的公共打印接口：构造临时 ASTDumper 实例并转储整个 ModuleAST
void dump(ModuleAST &module) { ASTDumper().dump(&module); }

} // namespace toy
