//===- Parser.h - Toy 语言语法解析器 -------------------------------------===//
//
// 本文件是 LLVM 项目的一部分，遵循 Apache License v2.0 与 LLVM 异常条款。
// 详见 https://llvm.org/LICENSE.txt 获取许可信息。
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// 本文件实现了 Toy 语言的语法解析器（Parser）。
// 它消费词法分析器（Lexer）输出的 Token 流，并构造出对应的抽象语法树（AST）。
//
//===----------------------------------------------------------------------===//

#ifndef TOY_PARSER_H
#define TOY_PARSER_H

#include "toy/AST.h"
#include "toy/Lexer.h"

#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/StringExtras.h"
#include "llvm/Support/raw_ostream.h"

#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace toy {

/// 这是一个面向 Toy 语言的简单递归下降解析器（Recursive Descent Parser）。
/// 递归下降的核心思想：为语法规则中的每个非终结符写一个对应的 parseXXX() 函数，
/// 遇到子规则时直接递归调用对应的子函数，天然贴合树形 AST 的构造过程。
///
/// 新手注意：这里只做“语法解析”并产出结构良好的 AST，不做语义检查或符号解析。
/// 例如源码里引用了未声明的变量，单看语法层面依然可能解析成功，后续阶段才会报错。
class Parser {
public:
    /// 为给定的词法分析器构造一个 Parser。
    Parser(Lexer& lexer)
        : lexer(lexer)
    {
    }

    /// 解析整个模块（Module）：顶层由一系列函数定义组成。
    std::unique_ptr<ModuleAST> parseModule()
    {
        // 递归下降解析器通常依赖“当前已就绪的 curToken”做分支判断。
        // 入口处先调用一次 getNextToken() 预热（prime）词法器，让第一个 Token 可读。
        lexer.getNextToken();

        // 逐个解析函数定义并收集到 functions 列表中。
        std::vector<FunctionAST> functions;
        while (auto f = parseDefinition()) {
            functions.push_back(std::move(*f));
            if (lexer.getCurToken() == tok_eof)
                break;
        }
        // 如果循环结束时还没到达文件尾（tok_eof），说明中间遇到了无法解析的内容或语法错误。
        if (lexer.getCurToken() != tok_eof)
            return parseError<ModuleAST>("nothing", "at end of module");

        return std::make_unique<ModuleAST>(std::move(functions));
    }

private:
    Lexer& lexer;

    /// 解析 return 语句。
    /// 语法规则：return :== return ; | return expr ;
    std::unique_ptr<ReturnExprAST> parseReturn()
    {
        auto loc = lexer.getLastLocation();
        // 消费掉 'return' 关键字 Token（新手注意：consume 通常会断言当前 Token 符合预期并推进到下一个）。
        lexer.consume(tok_return);

        // return 后面的返回值表达式是可选的（例如允许直接写 `return;`）。
        std::optional<std::unique_ptr<ExprAST>> expr;
        if (lexer.getCurToken() != ';') {
            expr = parseExpression();
            // 子解析失败时必须立刻返回 nullptr 向上传播错误，切忌继续往下走。
            if (!expr)
                return nullptr;
        }
        return std::make_unique<ReturnExprAST>(std::move(loc), std::move(expr));
    }

    /// 解析数字字面量。
    /// 语法规则：numberexpr ::= number
    std::unique_ptr<ExprAST> parseNumberExpr()
    {
        auto loc = lexer.getLastLocation();
        // 先取出当前 number Token 的数值，再消费该 Token。
        auto result = std::make_unique<NumberExprAST>(std::move(loc), lexer.getValue());
        lexer.consume(tok_number);
        return std::move(result);
    }

    /// 解析张量/数组字面量表达式。
    /// 语法规则：
    /// tensorLiteral ::= [ literalList ] | number
    /// literalList ::= tensorLiteral | tensorLiteral, literalList
    std::unique_ptr<ExprAST> parseTensorLiteralExpr()
    {
        auto loc = lexer.getLastLocation();
        lexer.consume(Token('['));

        // 保存当前嵌套层级下的元素列表（每个元素可以是嵌套数组 LiteralExprAST 或数字 NumberExprAST）。
        std::vector<std::unique_ptr<ExprAST>> values;
        // 保存当前层级及嵌套层级推导出的维度（shape）信息。
        std::vector<int64_t> dims;
        do {
            // 当前位置既可能是嵌套的 '[' 子数组，也可能是数字字面量。
            if (lexer.getCurToken() == '[') {
                values.push_back(parseTensorLiteralExpr());
                if (!values.back())
                    return nullptr; // 嵌套数组内部解析出错，直接向上返回 nullptr。
            } else {
                if (lexer.getCurToken() != tok_number)
                    return parseError<ExprAST>("<num> or [", "in literal expression");
                values.push_back(parseNumberExpr());
            }

            // 遇到 ']' 表示当前层字面量列表结束。
            if (lexer.getCurToken() == ']')
                break;

            // 同一层多个元素之间必须用 ',' 分隔。
            if (lexer.getCurToken() != ',')
                return parseError<ExprAST>("] or ,", "in literal expression");

            lexer.getNextToken(); // 消费 ','，准备解析下一个元素
        } while (true);

        // 新手注意：空数组 `[]` 在这里会被拒绝，因为后续维度推导需要至少一个元素。
        if (values.empty())
            return parseError<ExprAST>("<something>", "to fill literal expression");
        lexer.getNextToken(); // 消费闭合的 ']'

        /// 填充维度信息：第一维就是当前层元素的数量。
        dims.push_back(values.size());

        /// 如果包含嵌套数组字面量，则提取子维度并检查各行/各分支的维度是否规整一致
        /// （例如不允许 `[ [1, 2], [3] ]` 这种锯齿状不规则形状）。
        if (llvm::any_of(values, [](std::unique_ptr<ExprAST>& expr) {
                return llvm::isa<LiteralExprAST>(expr.get());
            })) {
            auto* firstLiteral = llvm::dyn_cast<LiteralExprAST>(values.front().get());
            if (!firstLiteral)
                return parseError<ExprAST>("uniform well-nested dimensions",
                    "inside literal expression");

            // 将首元素的维度追加到当前维度列表之后
            auto firstDims = firstLiteral->getDims();
            dims.insert(dims.end(), firstDims.begin(), firstDims.end());

            // 逐个校验其余元素是否也是同构的 LiteralExprAST 且维度完全一致。
            for (auto& expr : values) {
                auto* exprLiteral = llvm::cast<LiteralExprAST>(expr.get());
                if (!exprLiteral)
                    return parseError<ExprAST>("uniform well-nested dimensions",
                        "inside literal expression");
                if (exprLiteral->getDims() != firstDims)
                    return parseError<ExprAST>("uniform well-nested dimensions",
                        "inside literal expression");
            }
        }
        return std::make_unique<LiteralExprAST>(std::move(loc), std::move(values),
            std::move(dims));
    }

    /// 解析括号表达式：parenexpr ::= '(' expression ')'
    /// 新手注意：括号不新建 AST 节点，树的父子嵌套层级本身就体现了括号内的优先结合。
    std::unique_ptr<ExprAST> parseParenExpr()
    {
        lexer.getNextToken(); // 消费 '('
        auto v = parseExpression();
        if (!v)
            return nullptr;

        if (lexer.getCurToken() != ')')
            return parseError<ExprAST>(")", "to close expression with parentheses");
        lexer.consume(Token(')'));
        return v;
    }

    /// 解析标识符表达式：既可能是普通变量引用，也可能是函数/内置调用。
    /// identifierexpr
    ///   ::= identifier
    ///   ::= identifier '(' expression ')'
    std::unique_ptr<ExprAST> parseIdentifierExpr()
    {
        // 务必在消费 identifier Token 之前先把名字和位置拷贝出来，否则 getId()/getLastLocation() 会被覆盖。
        std::string name(lexer.getId());

        auto loc = lexer.getLastLocation();
        lexer.getNextToken(); // 消费标识符

        // 若紧跟的不是 '('，说明只是普通变量名引用，直接返回 VariableExprAST。
        if (lexer.getCurToken() != '(')
            return std::make_unique<VariableExprAST>(std::move(loc), name);

        // 紧跟 '('，按函数调用解析参数列表。
        lexer.consume(Token('('));
        std::vector<std::unique_ptr<ExprAST>> args;
        if (lexer.getCurToken() != ')') {
            while (true) {
                if (auto arg = parseExpression())
                    args.push_back(std::move(arg));
                else
                    return nullptr;

                if (lexer.getCurToken() == ')')
                    break;

                if (lexer.getCurToken() != ',')
                    return parseError<ExprAST>(", or )", "in argument list");
                lexer.getNextToken(); // 消费 ','
            }
        }
        lexer.consume(Token(')'));

        // 特殊处理内置调用 print(...)：要求且仅要求 1 个参数。
        if (name == "print") {
            if (args.size() != 1)
                return parseError<ExprAST>("<single arg>", "as argument to print()");

            return std::make_unique<PrintExprAST>(std::move(loc), std::move(args[0]));
        }

        // 普通用户自定义函数调用
        return std::make_unique<CallExprAST>(std::move(loc), name, std::move(args));
    }

    /// 解析“原子/初级表达式”（Primary Expression）：
    /// 它是二元运算符两侧最基本的操作数单元，避免直接写左递归导致无限递归。
    /// primary
    ///   ::= identifierexpr
    ///   ::= numberexpr
    ///   ::= parenexpr
    ///   ::= tensorliteral
    std::unique_ptr<ExprAST> parsePrimary()
    {
        switch (lexer.getCurToken()) {
        default:
            llvm::errs() << "unknown token '" << lexer.getCurToken()
                         << "' when expecting an expression\n";
            return nullptr;
        case tok_identifier:
            return parseIdentifierExpr();
        case tok_number:
            return parseNumberExpr();
        case '(':
            return parseParenExpr();
        case '[':
            return parseTensorLiteralExpr();
        // 遇到语句结束符 ';' 或块结束符 '}' 时，说明当前没有更多表达式可解析，返回 nullptr。
        case ';':
            return nullptr;
        case '}':
            return nullptr;
        }
    }

    /// 运算符优先级爬升（Operator Precedence Parsing）：
    /// 递归下降若直接写 `expr ::= expr '+' expr` 会产生左递归死循环，
    /// 因此把“基本操作数”交给 parsePrimary()，把“带优先级的右侧链式运算”交给 parseBinOpRHS()。
    /// exprPrec 表示调用方允许消费的“最低运算符优先级阈值”。
    ///
    /// binoprhs ::= ('+' primary)*
    std::unique_ptr<ExprAST> parseBinOpRHS(int exprPrec,
        std::unique_ptr<ExprAST> lhs)
    {
        // 循环处理当前层级及更高优先级的后续二元运算符
        while (true) {
            int tokPrec = getTokPrecedence();

            // 如果当前 Token 不是二元运算符（tokPrec == -1），或者优先级低于当前阈值 exprPrec，
            // 说明当前子表达式已经完整，把累积好的 lhs 返回给上层。
            if (tokPrec < exprPrec)
                return lhs;

            // 确认是合法的二元运算符，记录运算符与位置并消费该 Token。
            int binOp = lexer.getCurToken();
            lexer.consume(Token(binOp));
            auto loc = lexer.getLastLocation();

            // 解析运算符右侧的一个 primary 操作数。
            auto rhs = parsePrimary();
            if (!rhs)
                return parseError<ExprAST>("expression", "to complete binary operator");

            // 关键点：看紧跟在 rhs 后面的下一个运算符优先级 nextPrec。
            // 如果 nextPrec > tokPrec（例如 `a + b * c` 中 `+` 优先级 20，`*` 优先级 40），
            // 就让 `*` 优先与 rhs 结合，递归调用 parseBinOpRHS 构造出 `b * c` 作为新的 rhs。
            int nextPrec = getTokPrecedence();
            if (tokPrec < nextPrec) {
                rhs = parseBinOpRHS(tokPrec + 1, std::move(rhs));
                if (!rhs)
                    return nullptr;
            }

            // 将当前的 lhs、运算符与 rhs 合并为一个新的 BinaryExprAST，作为下一轮循环的 lhs（体现左结合）。
            lhs = std::make_unique<BinaryExprAST>(std::move(loc), binOp,
                std::move(lhs), std::move(rhs));
        }
    }

    /// 解析完整表达式：先拿左侧初级表达式，再用优先级 0 启动二元运算符右侧解析。
    /// expression::= primary binop rhs
    std::unique_ptr<ExprAST> parseExpression()
    {
        auto lhs = parsePrimary();
        if (!lhs)
            return nullptr;

        return parseBinOpRHS(0, std::move(lhs));
    }

    /// 解析类型形状标注：type ::= < shape_list >
    /// shape_list ::= num | num , shape_list
    std::unique_ptr<VarType> parseType()
    {
        if (lexer.getCurToken() != '<')
            return parseError<VarType>("<", "to begin type");
        lexer.getNextToken(); // 消费 '<'

        auto type = std::make_unique<VarType>();

        // 连续读取逗号分隔的维度数字，例如 <2, 3, 4>
        while (lexer.getCurToken() == tok_number) {
            type->shape.push_back(lexer.getValue());
            lexer.getNextToken();
            if (lexer.getCurToken() == ',')
                lexer.getNextToken();
        }

        if (lexer.getCurToken() != '>')
            return parseError<VarType>(">", "to end type");
        lexer.getNextToken(); // 消费 '>'
        return type;
    }

    /// 解析变量声明：以 `var` 开头，后跟变量名、可选的 `<形状>` 类型标注，以及 `=` 初始值表达式。
    /// decl ::= var identifier [ type ] = expr
    std::unique_ptr<VarDeclExprAST> parseDeclaration()
    {
        if (lexer.getCurToken() != tok_var)
            return parseError<VarDeclExprAST>("var", "to begin declaration");
        auto loc = lexer.getLastLocation();
        lexer.getNextToken(); // 消费 'var'

        if (lexer.getCurToken() != tok_identifier)
            return parseError<VarDeclExprAST>("identified",
                "after 'var' declaration");
        std::string id(lexer.getId());
        lexer.getNextToken(); // 消费变量名

        // 类型形状标注是可选的：若省略，留空交由后续推导或处理。
        std::unique_ptr<VarType> type;
        if (lexer.getCurToken() == '<') {
            type = parseType();
            if (!type)
                return nullptr;
        }

        if (!type)
            type = std::make_unique<VarType>();
        lexer.consume(Token('='));
        auto expr = parseExpression();
        return std::make_unique<VarDeclExprAST>(std::move(loc), std::move(id),
            std::move(*type), std::move(expr));
    }

    /// 解析代码块（Block）：由花括号 `{ ... }` 包围，内部是一组以分号 `;` 分隔的语句/表达式。
    ///
    /// block ::= { expression_list }
    /// expression_list ::= block_expr ; expression_list
    /// block_expr ::= decl | "return" | expr
    std::unique_ptr<ExprASTList> parseBlock()
    {
        if (lexer.getCurToken() != '{')
            return parseError<ExprASTList>("{", "to begin block");
        lexer.consume(Token('{'));

        auto exprList = std::make_unique<ExprASTList>();

        // 忽略多余的空语句（连续分号 `;`）。
        while (lexer.getCurToken() == ';')
            lexer.consume(Token(';'));

        while (lexer.getCurToken() != '}' && lexer.getCurToken() != tok_eof) {
            if (lexer.getCurToken() == tok_var) {
                // 变量声明语句
                auto varDecl = parseDeclaration();
                if (!varDecl)
                    return nullptr;
                exprList->push_back(std::move(varDecl));
            } else if (lexer.getCurToken() == tok_return) {
                // return 语句
                auto ret = parseReturn();
                if (!ret)
                    return nullptr;
                exprList->push_back(std::move(ret));
            } else {
                // 普通表达式（如赋值/运算/函数调用/print 等）
                auto expr = parseExpression();
                if (!expr)
                    return nullptr;
                exprList->push_back(std::move(expr));
            }
            // 块内每条语句/表达式后必须跟分号 ';'。
            if (lexer.getCurToken() != ';')
                return parseError<ExprASTList>(";", "after expression");

            // 吞掉多余的连续分号。
            while (lexer.getCurToken() == ';')
                lexer.consume(Token(';'));
        }

        if (lexer.getCurToken() != '}')
            return parseError<ExprASTList>("}", "to close block");

        lexer.consume(Token('}'));
        return exprList;
    }

    /// 解析函数原型（签名）：prototype ::= def id '(' decl_list ')'
    /// decl_list ::= identifier | identifier, decl_list
    std::unique_ptr<PrototypeAST> parsePrototype()
    {
        auto loc = lexer.getLastLocation();

        if (lexer.getCurToken() != tok_def)
            return parseError<PrototypeAST>("def", "in prototype");
        lexer.consume(tok_def);

        if (lexer.getCurToken() != tok_identifier)
            return parseError<PrototypeAST>("function name", "in prototype");

        std::string fnName(lexer.getId());
        lexer.consume(tok_identifier);

        if (lexer.getCurToken() != '(')
            return parseError<PrototypeAST>("(", "in prototype");
        lexer.consume(Token('('));

        // 解析形参列表（允许 0 个或多个逗号分隔的标识符）
        std::vector<std::unique_ptr<VariableExprAST>> args;
        if (lexer.getCurToken() != ')') {
            do {
                std::string name(lexer.getId());
                auto loc = lexer.getLastLocation();
                lexer.consume(tok_identifier);
                auto decl = std::make_unique<VariableExprAST>(std::move(loc), name);
                args.push_back(std::move(decl));
                if (lexer.getCurToken() != ',')
                    break;
                lexer.consume(Token(','));
                // 逗号后面必须紧跟下一个参数名，防止尾随逗号如 `def foo(a,)` 漏报
                if (lexer.getCurToken() != tok_identifier)
                    return parseError<PrototypeAST>(
                        "identifier", "after ',' in function parameter list");
            } while (true);
        }
        if (lexer.getCurToken() != ')')
            return parseError<PrototypeAST>(")", "to end function prototype");

        // 解析成功，消费 ')' 并构造 PrototypeAST。
        lexer.consume(Token(')'));
        return std::make_unique<PrototypeAST>(std::move(loc), fnName,
            std::move(args));
    }

    /// 解析完整函数定义：期望以 `def` 开头的函数原型，后跟由 `{ ... }` 包围的函数体代码块。
    ///
    /// definition ::= prototype block
    std::unique_ptr<FunctionAST> parseDefinition()
    {
        auto proto = parsePrototype();
        if (!proto)
            return nullptr;

        if (auto block = parseBlock())
            return std::make_unique<FunctionAST>(std::move(proto), std::move(block));
        return nullptr;
    }

    /// 获取当前待处理二元运算符的优先级；若不是已知二元运算符则返回 -1。
    int getTokPrecedence()
    {
        if (!isascii(lexer.getCurToken()))
            return -1;

        // 数值越大优先级越高（1 为最低优先级约定）。
        switch (static_cast<char>(lexer.getCurToken())) {
        case '-':
            return 20;
        case '+':
            return 20;
        case '*':
            return 40;
        default:
            return -1;
        }
    }

    /// 语法错误辅助函数：接收期望的 Token 描述和可选上下文信息，
    /// 从词法器获取行列号输出错误日志，并返回空智能指针 nullptr 表示解析失败。
    template <typename R, typename T, typename U = const char*>
    std::unique_ptr<R> parseError(T&& expected, U&& context = "")
    {
        auto curToken = lexer.getCurToken();
        llvm::errs() << "Parse error (" << lexer.getLastLocation().line << ", "
                     << lexer.getLastLocation().col << "): expected '" << expected
                     << "' " << context << " but has Token " << curToken;
        if (isprint(curToken))
            llvm::errs() << " '" << (char)curToken << "'";
        llvm::errs() << "\n";
        return nullptr;
    }
};

} // namespace toy

#endif // TOY_PARSER_H