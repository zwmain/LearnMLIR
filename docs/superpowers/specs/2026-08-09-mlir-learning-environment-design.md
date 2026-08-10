# MLIR Learning Environment Design

## Overview

Set up a minimal MLIR learning environment with `3rd/llvm-project` as a sub-repository. The main repo only builds Toy examples (from `mlir/examples/toy`) as an out-of-tree project, referencing pre-built LLVM+MLIR libraries.

## Architecture

```
LearnMLIR/
├── 3rd/llvm-project/          # LLVM monorepo (sub-repository, library source + reference)
├── scripts/
│   └── build-mlir.ps1         # One-time build script for LLVM+MLIR
├── llvm-build/                # LLVM+MLIR build output (gitignored)
├── build/                     # Toy project build output (gitignored)
├── src/toy/                   # Toy source copied from examples (tracked by main repo)
│   ├── Ch1/
│   ├── Ch2/
│   ├── ...
│   └── CMakeLists.txt
├── CMakeLists.txt             # Main repo CMake (standalone/find_package mode)
└── docs/superpowers/specs/
    └── 2026-08-09-mlir-learning-environment-design.md
```

## Build Script (`scripts/build-mlir.ps1`)

A one-time PowerShell script that builds only MLIR and its core LLVM dependencies:

```powershell
cmake -S 3rd/llvm-project/llvm -B llvm-build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DLLVM_ENABLE_PROJECTS=mlir `
  -DLLVM_TARGETS_TO_BUILD=Native `
  -DLLVM_INCLUDE_TESTS=OFF `
  -DLLVM_INCLUDE_EXAMPLES=OFF `
  -DLLVM_INSTALL_UTILS=ON

cmake --build llvm-build
```

Key flags:
- `-DLLVM_ENABLE_PROJECTS=mlir` — only MLIR, no clang/lld/etc.
- `-DLLVM_TARGETS_TO_BUILD=Native` — only host architecture target
- `-DLLVM_INSTALL_UTILS=ON` — provides FileCheck for testing
- No install prefix — uses `llvm-build/` directly, `MLIR_DIR` points to `llvm-build/lib/cmake/mlir`

## Main Repo CMake (`CMakeLists.txt`)

Uses the standalone pattern from `mlir/examples/standalone`:

```cmake
cmake_minimum_required(VERSION 3.20.0)
project(LearnMLIR LANGUAGES CXX C)

find_package(MLIR REQUIRED CONFIG)
find_package(LLVM REQUIRED CONFIG)

list(APPEND CMAKE_MODULE_PATH "${MLIR_CMAKE_DIR}")
list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")

include(TableGen)
include(AddLLVM)
include(AddMLIR)
include(HandleLLVMOptions)

include_directories(${LLVM_INCLUDE_DIRS})
include_directories(${MLIR_INCLUDE_DIRS})
link_directories(${LLVM_BUILD_LIBRARY_DIR})

add_subdirectory(src/toy)
```

## Toy Source (`src/toy/`)

Copied from `3rd/llvm-project/mlir/examples/toy/` with CMakeLists adapted from `add_llvm_example` to standalone `add_llvm_executable` + `target_link_libraries`. Each chapter's CMakeLists maps its toy dependencies (MLIRIR, MLIRParser, MLIRTransforms, etc.) directly.

The `src/toy/` structure mirrors the original:

```
src/toy/
├── CMakeLists.txt          # Defines targets for all chapters
├── Ch1/
│   ├── toyc.cpp
│   ├── parser/AST.cpp
│   ├── include/toy/
│   └── CMakeLists.txt
├── Ch2/
│   ├── toyc.cpp
│   ├── mlir/MLIRGen.cpp, Dialect.cpp
│   ├── include/toy/
│   └── CMakeLists.txt
├── ... (Ch3-Ch7)
```

### CMake Adaptation

The original `add_toy_chapter` macro wraps `add_llvm_example`, which is an LLVM-internal function. In standalone mode, each chapter's target is created with:

```cmake
add_llvm_executable(toyc-ch1 toyc.cpp parser/AST.cpp)
target_link_libraries(toyc-ch1 PRIVATE MLIRSupport)
```

## Build Output Organization

- LLVM+MLIR build output → `llvm-build/` (standalone, gitignored)
- Toy project build output → `build/` (gitignored)
- Both must be added to `.gitignore`

## Usage Workflow

1. **One-time LLVM+MLIR build**: `pwsh scripts/build-mlir.ps1`
2. **Configure Toy**: `cmake -S . -B build -DMLIR_DIR="$pwd/llvm-build/lib/cmake/mlir" -G Ninja`
3. **Build Toy**: `cmake --build build`
4. **Modify**: Edit `src/toy/` sources, rebuild incrementally (seconds)

## 3rd/llvm-project Management

Currently a plain git clone. Should be converted to a git submodule with `.gitmodules`:

```
git submodule add <repo-url> 3rd/llvm-project
```

This keeps the main repo independent and allows pinned LLVM versions.

## Non-Goals

- Building the full LLVM or clang
- In-tree modification of `3rd/llvm-project`
- CI/CD setup
- Python bindings