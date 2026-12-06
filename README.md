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

只编译项目本身，不编译 LLVM：

```bash
.\build.cmd            # Release（等价于 scripts\build-mlir.cmd）
.\build.cmd Debug      # 指定构建类型
```

### 3. 运行

```bash
build\bin\toyc-ch1.exe 3rd/llvm-project/mlir/test/Examples/Toy/Ch1/ast.toy --emit=ast
```
