//===- toyc.cpp - Toy 编译器入口程序 --------------------------------------===//
//
// 本文件是 LLVM 项目的一部分，遵循 Apache License v2.0 与 LLVM 异常条款。
// 详见 https://llvm.org/LICENSE.txt 获取许可信息。
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// 本文件实现了 Toy 编译器的命令行入口（main 函数及输入/输出驱动流程）。
// 在后续章节中，这里还会逐步接入 MLIR IR 生成（MLIRGen）和 Pass 降级/优化管线。
//
//===----------------------------------------------------------------------===//

#include "toy/AST.h"
#include "toy/Lexer.h"
#include "toy/Parser.h"

#include "llvm/ADT/StringRef.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/ErrorOr.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/raw_ostream.h"
#include <memory>
#include <string>
#include <system_error>

using namespace toy;
namespace cl = llvm::cl;

// 【LLVM 工具：llvm::cl 命令行参数解析库】
// 定义位置参数（cl::Positional）：输入文件路径，例如 `toyc foo.toy` 或 `toyc -`（从标准输入 stdin 读取）。
// cl::init("-") 表示默认从标准输入读取；cl::value_desc("filename") 用于 --help 帮助信息里的参数占位说明。
static cl::opt<std::string> inputFilename(cl::Positional,
    cl::desc("<input toy file>"),
    cl::init("-"),
    cl::value_desc("filename"));

namespace {
// 编译器可执行的操作类型：None 表示未指定输出动作，DumpAST 表示打印解析后的 AST。
enum Action { None,
    DumpAST };
} // namespace

// 定义枚举型命令行选项 `-emit=<action>`，例如 `-emit=ast`。
// cl::values(...) 把枚举值映射到命令行字符串选项（"ast"）及其帮助描述。
static cl::opt<enum Action>
    emitAction("emit", cl::desc("Select the kind of output desired"),
        cl::values(clEnumValN(DumpAST, "ast", "output the AST dump")));

/// 解析输入文件并返回构造好的 Toy AST；若读取失败或语法解析出错则返回 nullptr。
static std::unique_ptr<toy::ModuleAST>
parseInputFile(llvm::StringRef filename)
{
    // 【LLVM 工具：llvm::MemoryBuffer 与 llvm::ErrorOr】
    // getFileOrSTDIN 可以一次性把磁盘文件或标准输入（"-"）读入内存缓冲区，避免手动管理文件描述符与逐块读取。
    // llvm::ErrorOr<T> 是 LLVM 的“值或错误码”容器：成功时包含 T，失败时可通过 getError() 拿到 std::error_code。
    llvm::ErrorOr<std::unique_ptr<llvm::MemoryBuffer>> fileOrErr = llvm::MemoryBuffer::getFileOrSTDIN(filename);
    if (std::error_code ec = fileOrErr.getError()) {
        // 【LLVM 工具：llvm::errs()】输出错误提示到标准错误流（stderr）
        llvm::errs() << "Could not open input file: " << ec.message() << "\n";
        return nullptr;
    }

    // 【LLVM 工具：llvm::StringRef】
    // getBuffer() 返回指向缓冲区起止的只读视图（StringRef），不拷贝整份源码字符串，开销极低。
    auto buffer = fileOrErr.get()->getBuffer();

    // 执行流程第 2 步：创建词法分析器（传入缓冲区首尾迭代器与文件名，用于后续源码位置定位）
    LexerBuffer lexer(buffer.begin(), buffer.end(), std::string(filename));

    // 执行流程第 3 步：创建语法解析器并驱动解析整个模块（ModuleAST）
    Parser parser(lexer);
    return parser.parseModule();
}

int main(int argc, char** argv)
{
    // 执行流程第 1 步：解析命令行参数（如输入文件名、-emit=ast、--help 等）。
    // 若参数非法或传入了 --help，llvm::cl 会自动打印提示/帮助并结束进程。
    cl::ParseCommandLineOptions(argc, argv, "toy compiler\n");

    // 执行流程第 2~3 步：读取输入源并生成顶层 ModuleAST。
    auto moduleAST = parseInputFile(inputFilename);
    if (!moduleAST)
        return 1; // 解析失败，返回非零退出码

    // 执行流程第 4 步：根据 `-emit=...` 选项决定后续输出行为。
    switch (emitAction) {
    case Action::DumpAST:
        dump(*moduleAST); // 将 AST 树结构打印到标准错误流，方便检查语法解析结果
        return 0;
    default:
        // 目前第 1 章只实现了语法解析与 AST 打印，未指定 -emit=ast 时给出提示
        llvm::errs() << "No action specified (parsing only?), use -emit=<action>\n";
    }

    return 0;
}
/*

新手看懂 `toyc.cpp` 的 3 个关键点

1. 为什么 LLVM 自己造一套 `llvm::cl`、`MemoryBuffer`、`ErrorOr`、`StringRef`？
   LLVM / MLIR 工程体量大、对编译速度和二进制体积敏感，而且很多代码不走 C++ 异常（`- fno - exceptions`）。
   因此 LLVM 沉淀了一套自成体系的基础库：零拷贝视图（`StringRef`）、统一内存映射 / 缓冲读取（`MemoryBuffer`）、无异常错误返回（`ErrorOr`）以及声明式命令行解析（`llvm::cl`）[cite:3]。 2. * *整条前端管线是怎么串起来的？**
   `main` -> `cl::ParseCommandLineOptions`（拿参数）-> `parseInputFile`（读源码进 `MemoryBuffer` -> `LexerBuffer` 切 Token-> `Parser::parseModule()` 拼出 `ModuleAST`） ->根据 `emitAction` 执行 `dump(*moduleAST)`[cite:3]。 3. * *对照你的 ONNX->NPU 编译器驱动入口：** 思路是完全一样的——驱动入口（CLI `main`）负责** 解析参数（输入模型路径、目标芯片 / 架构配置、dump / 编译阶段开关）**->** 加载输入（把 `.onnx` 读入内存并反序列化 / 解析为中间表示）**->** 按指定阶段执行变换或打印（如 dump IR、跑 Pass、生成 NPU 指令 / 仿真输入）* * [cite:3]。

*/
