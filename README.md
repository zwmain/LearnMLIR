# LearnMLIR

学习MLIR的仓库，主要依赖以下资源

[MLIR官网教程](https://mlir.llvm.org/docs/Tutorials/)

[MLIR for beginners](https://github.com/j2kun/mlir-tutorial)


第一步，[构建和测试MLIR框架](https://mlir.llvm.org/getting_started/)

参考 [测试指导](https://mlir.llvm.org/getting_started/TestingGuide/) 运行测试

[基于Toy语言的教程](https://mlir.llvm.org/docs/Tutorials/Toy/Ch-1/)



## 使用流程

### 1. 构建 LLVM+MLIR（首次，约 30-40 分钟）

```bash
scripts\build-mlir.cmd
```

### 2. 构建 Toy

```bash
.\build.cmd          # Release 构建（需与 LLVM 构建类型一致）
.\build.cmd Debug     # Debug 构建（需先在 scripts\build-mlir.cmd 中设置 CMAKE_BUILD_TYPE=Debug）
```

### 3. 运行

```bash
build\bin\toyc-ch1.exe 3rd/llvm-project/mlir/test/Examples/Toy/Ch1/ast.toy --emit=ast
```
