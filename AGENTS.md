# AGENTS.md

本文件为在 `LearnMLIR` 仓库中工作的 AI 编码助手提供项目结构、构建约定、目录边界与验证规范说明。

## 1. 项目概览与目录边界

这是一个基于 **Out-of-Tree（Standalone CMake）** 模式在 Windows 上学习 MLIR 的仓库，围绕官方 Toy 语言教程（Ch1–Ch7）展开。

| 目录 / 文件 | 职责与操作边界 |
| :--- | :--- |
| `src/toy-study/` | **主动学习与手写实现区**（当前已包含 `Ch1`，目标 `study-toyc-ch1`）。新章节练习、代码注释与学习实践优先在此目录进行。 |
| `src/toy/` | **官方参考实现区**（来自 `3rd/llvm-project/mlir/examples/toy` 的 Ch1–Ch7，目标 `toyc-ch1` ~ `toyc-ch7`，已适配独立 CMake）。作为对照基线，**除非用户明确要求，不要修改其中的源码**。 |
| `3rd/llvm-project/` | Git submodule 引入的上游 LLVM/MLIR 源码与测试输入。**严禁直接修改此子模块内的文件**；仅用于查阅 MLIR API 源码及使用 `mlir/test/Examples/Toy/Ch*/*.toy` 测试用例。 |
| `llvm-build/` | 预编译好的 LLVM+MLIR install 树（已 gitignore）。项目 CMake 通过 `MLIR_DIR` / `LLVM_DIR` 指向此处。 |
| `build/` / `build-clang/` | 项目自身构建输出目录（已 gitignore，分别对应 MSVC 与 `clang-cl` 工具链）。可执行文件位于 `<build_dir>/bin/`。 |
| `scripts/` | 构建脚本。`build-msvc.cmd` / `build-clang.cmd` 用于全量构建 LLVM+MLIR；`build-mlir-*.cmd` 与 `build-mlir.ps1` 用于仅构建本仓库。 |
| `docs/` | 学习笔记与设计文档（如 `docs/toy-lexer/`、`docs/superpowers/`）。 |

> [!IMPORTANT]
> **不要主动运行 `scripts\build-msvc.cmd` 或 `scripts\build-clang.cmd`**，除非用户明确要求重新编译 LLVM/MLIR（耗时约 30–40 分钟）。日常开发只需编译主项目本身。

---

## 2. 构建与工具链约定

项目使用 **Windows + CMake + Ninja + C++17**（见根目录 [CMakeLists.txt](CMakeLists.txt)）。

### 常用构建命令

在仓库根目录执行：

```powershell
# 默认：Release + MSVC -> build\
.\build.cmd

# Debug 构建（用于调试，仍保留完整 PDB 与 /Od /Zi /RTC1）
.\build.cmd Debug

# 使用 clang-cl + lld-link（输出到 build-clang\）
.\build.cmd Release clang
.\build.cmd Debug clang
```

- 也可直接调用 `scripts\build-mlir-msvc.cmd`、`scripts\build-mlir-clang.cmd`（`scripts\build-mlir.cmd` 为 msvc 别名）。
- 若已完成过首次 CMake 配置，增量编译可直接运行 `cmake --build build`（或 `cmake --build build-clang`），或在已加载 `vcvars64.bat` 的终端中调用 `scripts\build-mlir.ps1 -NoConfigure`。

### 关键 CMake / ABI 约束

1. **MSVC CRT 固定为 `/MD`（`MultiThreadedDLL`）**：`llvm-build/` 是 Release 构建，链接了 Release CRT。根目录 `CMakeLists.txt` 在 `find_package(MLIR/LLVM)` 之后强制将 `CMAKE_MSVC_RUNTIME_LIBRARY` 设为 `MultiThreadedDLL`，使 `Debug` 构建也能无 `LNK2038` 错误地链接 `llvm-build/`。**切勿改回 `/MDd` 或 `/MT`**。
2. **UTF-8 编码**：MSVC 下启用了 `/utf-8`（支持中文注释与文档），所有源码和文档文件必须保持 **UTF-8** 编码。
3. **Clang 工具链路径**：`clang-cl` 模式依赖 MSVC 环境（Windows SDK / STL 头文件与库）及 `C:\Program Files\LLVM\bin` 下的 `clang-cl.exe`、`lld-link.exe`；`build-mlir-clang.cmd` 已处理环境加载，不要在脚本外硬编码覆盖 `CC`/`CXX` 绕过它。

---

## 3. 在 `src/toy-study/` 中扩展新章节

1. **命名防冲突**：`src/toy-study/CMakeLists.txt` 定义了 `add_toy_study_chapter` 宏（`src/toy/CMakeLists.txt` 使用 `add_toy_reference_chapter`）。新增章节目标名必须使用 `study-` 前缀（如 `study-toyc-ch2`），避免与 `toyc-ch1` ~ `toyc-ch7` 冲突。
2. **注册子目录与源码/头文件路径规范**：
   - 在 `src/toy-study/CMakeLists.txt` 中追加 `add_subdirectory(ChN)`。
   - 源码收集统一使用 `file(GLOB_RECURSE STUDY_TOY_CH<N>_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")`。
   - 禁用目录级 `include_directories(...)`，统一使用 `target_include_directories(<target> PRIVATE ...)` 显式指定 `"${CMAKE_CURRENT_SOURCE_DIR}/include"`（Ch2+ 加上 `"${CMAKE_CURRENT_BINARY_DIR}/include"`，含 `ToyCombine.inc` 的 Ch3+ 再加上 `"${CMAKE_CURRENT_BINARY_DIR}"`）。
3. **TableGen 与 MLIR 依赖参考**：
   - Ch1 仅需 `MLIRSupport` 与 LLVM `Support`。
   - Ch2+ 涉及方言（Dialect）、ODS（`Ops.td`）、重写规则（`ToyCombine.td`）、接口（`ShapeInferenceInterface.td`）与 Lowering 时，请对照 `src/toy/Ch2` ~ `src/toy/Ch7` 的 `CMakeLists.txt` 与 `include/toy/CMakeLists.txt` 配置 `mlir_tablegen`、`add_public_tablegen_target` 与 `MLIR*` 链接库；注意跨目录 `.td` 引用（如 `ToyCombine.td` 引用 `toy/Ops.td`、`Ops.td` 引用 `toy/ShapeInferenceInterface.td`）须通过 `mlir_tablegen(... EXTRA_INCLUDES ...)` 显式传入搜索路径。
   - Ch6/Ch7 依赖 JIT（`MLIRExecutionEngine`、`OrcJIT`、`nativecodegen`），需保留 `if(NOT MLIR_ENABLE_EXECUTION_ENGINE)` 保护。

---

## 4. 验证与调试

- **运行对比测试**：使用 `3rd/llvm-project/mlir/test/Examples/Toy/` 中对应章节的 `.toy` 文件验证输出，并可与 `toyc-chN.exe` 的输出逐行对比：

```powershell
# Ch1 AST 验证示例
.\build\bin\study-toyc-ch1.exe 3rd\llvm-project\mlir\test\Examples\Toy\Ch1\ast.toy --emit=ast
.\build\bin\toyc-ch1.exe       3rd\llvm-project\mlir\test\Examples\Toy\Ch1\ast.toy --emit=ast

# 后续章节（如 MLIR / Lowering / LLVM IR）
.\build\bin\toyc-ch2.exe 3rd\llvm-project\mlir\test\Examples\Toy\Ch2\codegen.toy --emit=mlir
```

- **可用 MLIR CLI 工具**：`llvm-build\bin\` 中包含 `mlir-opt.exe` 与 `mlir-tblgen.exe`，可用于手动调试 IR Pass 或检查 TableGen 生成结果。
- **修改验证原则**：改动任何 C++ / CMake / `.td` 文件后，务必执行对应构建命令确认编译通过，并运行相应章节的 `.toy` 用例验证行为。

---

## 5. 代码风格与学习注释规范

- **格式化**：遵循根目录 [.clang-format](.clang-format)（`BasedOnStyle: WebKit`，`NamespaceIndentation: None`）。
- **注释风格**：`src/toy-study/` 中的代码包含面向学习的中文注释（用于解释词法/语法分析逻辑以及 `llvm::cl`、`llvm::MemoryBuffer`、`llvm::StringRef`、MLIR Op/Pass/Interface 等组件用法）。修改 `src/toy-study/` 时应保留并延续清晰、准确的中文说明，避免无故删改既有学习笔记。
- **调试配置**：`.vscode/launch.json` 处于 `.gitignore` 中，记录了本地 VS Code `cppvsdbg` 调试配置；除非用户要求，否则无需主动改动。
