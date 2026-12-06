# LearnMLIR

学习MLIR的仓库，主要依赖以下资源

[MLIR官网教程](https://mlir.llvm.org/docs/Tutorials/)

[MLIR for beginners](https://github.com/j2kun/mlir-tutorial)


第一步，[构建和测试MLIR框架](https://mlir.llvm.org/getting_started/)

参考 [测试指导](https://mlir.llvm.org/getting_started/TestingGuide/) 运行测试

[基于Toy语言的教程](https://mlir.llvm.org/docs/Tutorials/Toy/Ch-1/)



## 使用流程

### 1. 构建 LLVM+MLIR（仅首次 / 升级 LLVM 时需要，约 30-40 分钟）

构建目录为 `build-llvm\`，结束后自动 `cmake --install` 到 `llvm-build\`（项目只依赖这份 install 产物）。
二选一：

```bash
scripts\build-msvc.cmd      # MSVC + Ninja
scripts\build-clang.cmd     # clang-cl + lld（更快）
```

### 2. 构建 Toy

只编译项目本身，不编译 LLVM。两种工具链任选，产物目录不同：

```bash
.\build.cmd                       # Release + MSVC -> build\
.\build.cmd Release clang         # Release + clang-cl -> build-clang\
.\build.cmd Debug                 # Debug + MSVC
.\build.cmd Debug clang           # Debug + clang-cl
```

也可直接调用 `scripts\build-mlir-msvc.cmd` / `scripts\build-mlir-clang.cmd`
（`scripts\build-mlir.cmd` 是 msvc 版本的别名）。

两个工具链共用 `llvm-build\` 这份 install 树：LLVM 由 clang-cl 构建，本项目可由
MSVC 或 clang-cl 构建，二者同属 MSVC ABI（同一份 STL、同样的名字修饰与异常表布局），
因此可以互相链接。注意 `llvm-build\` 是 Release 构建，项目的 CRT 被固定在 `/MD`
（见 `CMakeLists.txt`），所以 Debug 构建也能链接它，同时仍保留 `/Od /Zi /RTC1`
与完整 PDB。

### 3. 运行

```bash
build\bin\toyc-ch1.exe        3rd/llvm-project/mlir/test/Examples/Toy/Ch1/ast.toy --emit=ast
build-clang\bin\toyc-ch1.exe  3rd/llvm-project/mlir/test/Examples/Toy/Ch1/ast.toy --emit=ast
```
