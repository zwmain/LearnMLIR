#ifndef TOY_AST_H
#define TOY_AST_H

#include "toy/AST.h"
#include "toy/Lexer.h"

#include <cstdint>
#include <llvm/ADT/ArrayRef.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/Support/Casting.h>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace toy {

// 带有shape信息的变量类型
struct VarType {
    std::vector<int64_t> shape;
};

// 所有表达式节点的基类
class ExprAST {
public:
    enum ExprASTKind {
        Expr_VarDecl,
        Expr_Return,
        Expr_Num,
        Expr_Literal,
        Expr_Var,
        Expr_BinOp,
        Expr_Call,
        Expr_Print,
    };

    ExprAST(ExprASTKind kind, Location location)
        : kind(kind)
        , location(std::move(location))
    {
    }
    virtual ~ExprAST() = default;

    ExprASTKind getKind() const { return kind; }
    const Location& loc() { return location; }

private:
    const ExprASTKind kind;
    Location location;
};

// 表达式列表
using ExprASTList = std::vector<std::unique_ptr<ExprAST>>;

class NumberExprAST : public ExprAST {
public:
    NumberExprAST(Location loc, double val)
        : ExprAST(Expr_Num, std::move(loc))
        , val(val)
    {
    }
    double getValue() { return val; }
    // llvm格式的RTTI
    static bool classof(const ExprAST* c)
    {
        return c->getKind() == Expr_Num;
    }

private:
    double val = 0;
};

// 字面量表达式
class LiteralExprAST : public ExprAST {
public:
    LiteralExprAST(Location loc, std::vector<std::unique_ptr<ExprAST>> values,
        std::vector<int64_t> dims)
        : ExprAST(Expr_Literal, std::move(loc))
        , values(std::move(values))
        , dims(std::move(dims))
    {
    }
    llvm::ArrayRef<std::unique_ptr<ExprAST>> getValues() { return values; }
    llvm::ArrayRef<int64_t> getDims() { return dims; }
    // llvm样式的RTTI
    static bool classof(const ExprAST* c)
    {
        return c->getKind() == Expr_Literal;
    }

private:
    std::vector<std::unique_ptr<ExprAST>> values;
    std::vector<int64_t> dims;
};

// 变量表达式，或者说变量名表达式
class VariableExprAST : public ExprAST {
public:
    VariableExprAST(Location loc, llvm::StringRef name)
        : ExprAST(Expr_Var, std::move(loc))
        , name(name)
    {
    }
    llvm::StringRef getName() { return name; }
    // llvm样式的RTTI
    static bool classof(const ExprAST* c) { return c->getKind() == Expr_Var; }

private:
    std::string name;
};

// 变量定义/声明表达式
class VarDeclExprAST : public ExprAST {
public:
    VarDeclExprAST(Location loc, llvm::StringRef name, VarType type,
        std::unique_ptr<ExprAST> initVal)
        : ExprAST(Expr_VarDecl, std::move(loc))
        , name(name)
        , type(std::move(type))
        , initVal(std::move(initVal))
    {
    }

    llvm::StringRef getName() { return name; }
    ExprAST* getInitVal() { return initVal.get(); }
    const VarType& getType() { return type; }
    // llvm样式的RTTI
    static bool classof(const ExprAST* c) { return c->getKind() == Expr_VarDecl; }

private:
    std::string name;
    VarType type;
    std::unique_ptr<ExprAST> initVal;
};

// return表达式
class ReturnExprAST : public ExprAST {
public:
    ReturnExprAST(Location loc, std::optional<std::unique_ptr<ExprAST>> expr)
        : ExprAST(Expr_Return, std::move(loc))
        , expr(std::move(expr))
    {
    }
    std::optional<ExprAST*> getExpr()
    {
        if (expr.has_value()) {
            return expr->get();
        }
        return std::nullopt;
    }
    static bool classof(const ExprAST* c)
    {
        return c->getKind() == Expr_Return;
    }

private:
    // 被return的表达式，比如return a+b;里面的a+b就是一个return所返回表达式
    std::optional<std::unique_ptr<ExprAST>> expr;
};

// 二元操作表达式
class BinaryExprAST : public ExprAST {
public:
    BinaryExprAST(Location loc, char op, std::unique_ptr<ExprAST> lhs,
        std::unique_ptr<ExprAST> rhs)
        : ExprAST(Expr_BinOp, std::move(loc))
        , op(op)
        , lhs(std::move(lhs))
        , rhs(std::move(rhs))
    {
    }
    char getOp() { return op; }
    ExprAST* getLHS() { return lhs.get(); }
    ExprAST* getRHS() { return rhs.get(); }
    static bool classof(const ExprAST* c) { return c->getKind() == Expr_BinOp; }

private:
    char op;
    std::unique_ptr<ExprAST> lhs, rhs;
};

// 函数调用表达式，比如：foo()、foo(a,a+b)
class CallExprAST : public ExprAST {
public:
    CallExprAST(Location loc, const std::string& callee,
        std::vector<std::unique_ptr<ExprAST>> args)
        : ExprAST(Expr_Call, std::move(loc))
        , callee(callee)
        , args(std::move(args))
    {
    }
    llvm::StringRef getCallee() { return callee; }
    llvm::ArrayRef<std::unique_ptr<ExprAST>> getArgs() { return args; }
    static bool classof(const ExprAST* c) { return c->getKind() == Expr_Call; }

private:
    std::string callee; // 保存被调用函数的名字（如 "foo"）
    std::vector<std::unique_ptr<ExprAST>> args;
};

// print表达式，用来演示内置调用，所以单独作为一种表达式存在
class PrintExprAST : public ExprAST {
public:
    PrintExprAST(Location loc, std::unique_ptr<ExprAST> arg)
        : ExprAST(Expr_Print, std::move(loc))
        , arg(std::move(arg))
    {
    }
    ExprAST* getArg() { return arg.get(); }

    /// LLVM style RTTI
    static bool classof(const ExprAST* c) { return c->getKind() == Expr_Print; }

private:
    std::unique_ptr<ExprAST> arg;
};

// 函数 原型/签名，是函数签名/声明的描述（函数名 + 形参列表 + 位置）
// 和 FunctionAST（函数定义）的关系：
// 一个完整函数通常由 “原型（PrototypeAST）” + “函数体（函数体语句/表达式列表）” 组成。
// 原型定义了函数叫什么名字、接收哪些形参（以及参数个数/顺序）；
// 函数体则定义了具体怎么算。
class PrototypeAST {
public:
    PrototypeAST(Location location, const std::string& name,
        std::vector<std::unique_ptr<VariableExprAST>> args)
        : location(location)
        , name(name)
        , args(std::move(args))
    {
    }
    const Location& loc() { return location; }
    llvm::StringRef getName() const { return name; }
    llvm::ArrayRef<std::unique_ptr<VariableExprAST>> getArgs() { return args; }

private:
    Location location;
    std::string name;
    std::vector<std::unique_ptr<VariableExprAST>> args;
};

// 函数本体，同时持有函数签名和内容才是一个完整的函数定义
class FunctionAST {
public:
    FunctionAST(std::unique_ptr<PrototypeAST> proto,
        std::unique_ptr<ExprASTList> body)
        : proto(std::move(proto))
        , body(std::move(body))
    {
    }
    PrototypeAST* getProto() { return proto.get(); }
    ExprASTList* getBody() { return body.get(); }

private:
    std::unique_ptr<PrototypeAST> proto;
    std::unique_ptr<ExprASTList> body;
};

// 表示“整个编译单元/源文件顶层的一组函数集合”，
// 也就是前端解析完一份源码（或一个模型/模块）后交给后续阶段处理的顶层容器。
class ModuleAST {
public:
    ModuleAST(std::vector<FunctionAST> functions)
        : functions(std::move(functions))
    {
    }

    auto begin() { return functions.begin(); }
    auto end() { return functions.end(); }

private:
    std::vector<FunctionAST> functions;
};

// 打印AST，module ast作为根节点
void dump(ModuleAST &);


}

#endif
