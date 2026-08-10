# MLIR Learning Environment Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Set up a minimal MLIR learning environment where the main repo builds Toy examples (from `mlir/examples/toy`) as an out-of-tree project, referencing a pre-built LLVM+MLIR installation from `3rd/llvm-project`.

**Architecture:** `3rd/llvm-project` is a sub-repository (LLVM monorepo). A one-time PowerShell script builds only MLIR+LLVM core into `llvm-build/`. The main repo's CMake uses the `find_package(MLIR)` standalone pattern to build Toy source copied into `src/toy/`, with build output in `build/`.

**Tech Stack:** CMake (≥3.20), Ninja, PowerShell 5.1, LLVM, MLIR, TableGen

## Global Constraints

- Windows / PowerShell 5.1 environment (CLAUDE.md)
- LLVM build output → `llvm-build/` (gitignored)
- Toy build output → `build/` (gitignored)
- `3rd/llvm-project` must remain unmodified (reference + library source only)
- Toy source lives in `src/toy/` — must be tracked by main repo git
- CMake minimum version 3.20.0
- C++17 standard
- Keep `src/toy/` structure mirroring the original toy example exactly

---

### Task 1: Initialize git submodule and update .gitignore

**Files:**
- Create: `.gitmodules`
- Modify: `.gitignore`

**Interfaces:**
- Consumes: Existing plain clone at `3rd/llvm-project`
- Produces: `3rd/llvm-project` registered as a git submodule; `.gitignore` covers `llvm-build/` and `build/`

- [ ] **Step 1: Register 3rd/llvm-project as a git submodule**

Run (from repo root):
```powershell
git submodule add <llvm-project-repo-url> 3rd/llvm-project
```

Note: The directory already contains a git repo. If `git submodule add` fails because the path is not empty, instead:
1. Verify `.gitmodules` content is correct:
```ini
[submodule "3rd/llvm-project"]
	path = 3rd/llvm-project
	url = <llvm-project-repo-url>
```
2. Stage it manually: `git add .gitmodules 3rd/llvm-project`

- [ ] **Step 2: Add build directories to .gitignore**

Append to `.gitignore`:
```gitignore
# MLIR build outputs
llvm-build/
```

Note: `build/` is already ignored by the existing `build/` pattern.

- [ ] **Step 3: Verify submodule configured**

Run: `git submodule status`
Expected: shows `3rd/llvm-project` with a leading `-` (uninitialized) or `+` (modified) marker.

- [ ] **Step 4: Commit**

```powershell
git add .gitmodules .gitignore
git commit -m "chore: add llvm-project submodule and ignore build outputs"
```

---

### Task 2: Create LLVM+MLIR build script

**Files:**
- Create: `scripts/build-mlir.ps1`

**Interfaces:**
- Consumes: `3rd/llvm-project/llvm` as CMake source
- Produces: Built libraries in `llvm-build/`, including `llvm-build/lib/cmake/mlir/MLIRConfig.cmake` and `llvm-build/lib/cmake/llvm/LLVMConfig.cmake` (used by Task 4's `find_package`)

- [ ] **Step 1: Create the build script**

Create `scripts/build-mlir.ps1`:
```powershell
# Builds only MLIR + LLVM core from 3rd/llvm-project into llvm-build/.
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$llvmSrc = Join-Path $root "3rd/llvm-project/llvm"
$buildDir = Join-Path $root "llvm-build"

if (-not (Test-Path $llvmSrc)) {
    Write-Error "LLVM source not found at $llvmSrc"
    exit 1
}

# Ensure submodule is initialized
git submodule update --init --recursive 2>$null

cmake -S $llvmSrc -B $buildDir -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DLLVM_ENABLE_PROJECTS=mlir `
  -DLLVM_TARGETS_TO_BUILD=Native `
  -DLLVM_INCLUDE_TESTS=OFF `
  -DLLVM_INCLUDE_EXAMPLES=OFF `
  -DLLVM_INSTALL_UTILS=ON

cmake --build $buildDir
```

Key flags:
- `-DLLVM_ENABLE_PROJECTS=mlir` — only MLIR, no clang/lld/etc.
- `-DLLVM_TARGETS_TO_BUILD=Native` — only host architecture target
- `-DLLVM_INSTALL_UTILS=ON` — provides FileCheck for testing
- No install prefix — uses `llvm-build/` directly

- [ ] **Step 2: Verify script syntax**

Run: `pwsh -NoProfile -Command "& { [scriptblock]::Create((Get-Content 'scripts/build-mlir.ps1' -Raw)) > $null; 'OK' }"`
Expected: `OK` (parses without error)

- [ ] **Step 3: Commit**

```powershell
git add scripts/build-mlir.ps1
git commit -m "feat: add MLIR build script"
```

---

### Task 3: Create root CMakeLists.txt (standalone mode)

**Files:**
- Create: `CMakeLists.txt`

**Interfaces:**
- Consumes: `find_package(MLIR)` / `find_package(LLVM)` from `llvm-build/`
- Produces: Configured CMake project with `src/toy` subdirectory; sets up include dirs, module paths, and helper includes used by all Toy chapters

- [ ] **Step 1: Create root CMakeLists.txt**

Create `CMakeLists.txt`:
```cmake
cmake_minimum_required(VERSION 3.20.0)
project(LearnMLIR LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17 CACHE STRING "C++ standard to conform to")

find_package(MLIR REQUIRED CONFIG)
find_package(LLVM REQUIRED CONFIG)

message(STATUS "Using MLIRConfig.cmake in: ${MLIR_DIR}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

list(APPEND CMAKE_MODULE_PATH "${MLIR_CMAKE_DIR}")
list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")

include(TableGen)
include(AddLLVM)
include(AddMLIR)
include(HandleLLVMOptions)

set(LLVM_RUNTIME_OUTPUT_INTDIR ${CMAKE_BINARY_DIR}/bin)
set(LLVM_LIBRARY_OUTPUT_INTDIR ${CMAKE_BINARY_DIR}/lib)

include_directories(${LLVM_INCLUDE_DIRS})
include_directories(${MLIR_INCLUDE_DIRS})
link_directories(${LLVM_BUILD_LIBRARY_DIR})
add_definitions(${LLVM_DEFINITIONS})

add_subdirectory(src/toy)
```

- [ ] **Step 2: Verify CMake parses (may fail without built MLIR — this is expected)**

Run: `cmake -S . -B build -DMLIR_DIR="$pwd/llvm-build/lib/cmake/mlir" -G Ninja 2>&1 | Select-Object -First 20`
Expected: Runs; if `llvm-build/` is empty it will fail at `find_package(MLIR)` and that's fine for now. The important thing is the file has no syntax errors.

- [ ] **Step 3: Commit**

```powershell
git add CMakeLists.txt
git commit -m "feat: add root CMakeLists in standalone mode"
```

---

### Task 4: Copy Ch1 and adapt CMake

**Files:**
- Create: `src/toy/CMakeLists.txt`
- Create: `src/toy/Ch1/` (copy of `3rd/llvm-project/mlir/examples/toy/Ch1/`)
- Modify: `src/toy/Ch1/CMakeLists.txt`

**Interfaces:**
- Consumes: `add_llvm_executable`, `llvm_update_compile_flags`, `mlir_check_all_link_libraries` (from AddLLVM/AddMLIR includes in Task 3)
- Produces: `toyc-ch1` executable target

- [ ] **Step 1: Create src/toy root CMakeLists.txt**

Create `src/toy/CMakeLists.txt`:
```cmake
add_custom_target(Toy)

macro(add_toy_chapter name)
  add_dependencies(Toy ${name})
  add_llvm_executable(${name} ${ARGN})
  llvm_update_compile_flags(${name})
  mlir_check_all_link_libraries(${name})
endmacro(add_toy_chapter name)

add_subdirectory(Ch1)
```

- [ ] **Step 2: Copy Ch1 source files**

Run:
```powershell
New-Item -ItemType Directory -Path "src/toy/Ch1" -Force
Copy-Item -Recurse "3rd/llvm-project/mlir/examples/toy/Ch1/*" "src/toy/Ch1/"
```

- [ ] **Step 3: Adapt Ch1/CMakeLists.txt**

Create `src/toy/Ch1/CMakeLists.txt`:
```cmake
set(LLVM_LINK_COMPONENTS
  Support
  )

add_toy_chapter(toyc-ch1
  toyc.cpp
  parser/AST.cpp
  )
include_directories(include/)
target_link_libraries(toyc-ch1
  PRIVATE
    MLIRSupport)
```

- [ ] **Step 4: Verify file structure**

Run: `Get-ChildItem -Recurse src/toy/Ch1 | Select-Object FullName`
Expected: `toyc.cpp`, `parser/AST.cpp`, `include/toy/AST.h`, `include/toy/Lexer.h`, `include/toy/Parser.h`, `CMakeLists.txt`

- [ ] **Step 5: Commit**

```powershell
git add src/toy
git commit -m "feat: add Toy Ch1 as standalone target"
```

---

### Task 5: Copy Ch2 with TableGen dialect generation

**Files:**
- Create: `src/toy/Ch2/` (copy of `3rd/llvm-project/mlir/examples/toy/Ch2/`)
- Modify: `src/toy/Ch2/CMakeLists.txt`

**Interfaces:**
- Consumes: `mlir_tablegen`, `add_public_tablegen_target` (from AddMLIR include)
- Produces: `toyc-ch2` executable + `ToyCh2OpsIncGen` TableGen target

- [ ] **Step 1: Copy Ch2 source files**

Run:
```powershell
New-Item -ItemType Directory -Path "src/toy/Ch2" -Force
Copy-Item -Recurse "3rd/llvm-project/mlir/examples/toy/Ch2/*" "src/toy/Ch2/"
```

- [ ] **Step 2: Adapt Ch2/CMakeLists.txt**

Create `src/toy/Ch2/CMakeLists.txt`:
```cmake
add_subdirectory(include)

set(LLVM_LINK_COMPONENTS
  Support
  )

add_toy_chapter(toyc-ch2
  toyc.cpp
  parser/AST.cpp
  mlir/MLIRGen.cpp
  mlir/Dialect.cpp

  DEPENDS
  ToyCh2OpsIncGen
  )

include_directories(include/)
include_directories(${CMAKE_CURRENT_BINARY_DIR}/include/)
target_link_libraries(toyc-ch2
  PRIVATE
    MLIRAnalysis
    MLIRFunctionInterfaces
    MLIRIR
    MLIRParser
    MLIRSideEffectInterfaces
    MLIRTransforms)
```

- [ ] **Step 3: Add Ch2 to src/toy root CMakeLists.txt**

Modify `src/toy/CMakeLists.txt` — add after `add_subdirectory(Ch1)`:
```cmake
add_subdirectory(Ch2)
```

- [ ] **Step 4: Verify TableGen include files are unmodified**

Run: `Get-Content "src/toy/Ch2/include/toy/CMakeLists.txt"`
Expected: The original content (4 `mlir_tablegen` calls + `add_public_tablegen_target(ToyCh2OpsIncGen)`). No changes needed.

- [ ] **Step 5: Commit**

```powershell
git add src/toy
git commit -m "feat: add Toy Ch2 with TableGen dialect"
```

---

### Task 6: Copy Ch3 with combine patterns

**Files:**
- Create: `src/toy/Ch3/` (copy of `3rd/llvm-project/mlir/examples/toy/Ch3/`)
- Modify: `src/toy/Ch3/CMakeLists.txt`

**Interfaces:**
- Consumes: `mlir_tablegen` with `-gen-rewriters` for `ToyCombine.td`
- Produces: `toyc-ch3` executable + `ToyCh3OpsIncGen` + `ToyCh3CombineIncGen` targets

- [ ] **Step 1: Copy Ch3 source files**

Run:
```powershell
New-Item -ItemType Directory -Path "src/toy/Ch3" -Force
Copy-Item -Recurse "3rd/llvm-project/mlir/examples/toy/Ch3/*" "src/toy/Ch3/"
```

- [ ] **Step 2: Adapt Ch3/CMakeLists.txt**

Create `src/toy/Ch3/CMakeLists.txt`:
```cmake
include_directories(include)
add_subdirectory(include)

set(LLVM_LINK_COMPONENTS
  Support
  )

set(LLVM_TARGET_DEFINITIONS mlir/ToyCombine.td)
mlir_tablegen(ToyCombine.inc -gen-rewriters)
add_public_tablegen_target(ToyCh3CombineIncGen)

add_toy_chapter(toyc-ch3
  toyc.cpp
  parser/AST.cpp
  mlir/MLIRGen.cpp
  mlir/Dialect.cpp
  mlir/ToyCombine.cpp

  DEPENDS
  ToyCh3OpsIncGen
  ToyCh3CombineIncGen
  )

include_directories(${CMAKE_CURRENT_BINARY_DIR})
include_directories(${CMAKE_CURRENT_BINARY_DIR}/include/)
target_link_libraries(toyc-ch3
  PRIVATE
    MLIRAnalysis
    MLIRFunctionInterfaces
    MLIRIR
    MLIRParser
    MLIRPass
    MLIRSideEffectInterfaces
    MLIRTransforms)
```

- [ ] **Step 3: Add Ch3 to src/toy root CMakeLists.txt**

Modify `src/toy/CMakeLists.txt` — add after `add_subdirectory(Ch2)`:
```cmake
add_subdirectory(Ch3)
```

- [ ] **Step 4: Commit**

```powershell
git add src/toy
git commit -m "feat: add Toy Ch3 with combine patterns"
```

---

### Task 7: Copy Ch4 with shape inference interfaces

**Files:**
- Create: `src/toy/Ch4/` (copy of `3rd/llvm-project/mlir/examples/toy/Ch4/`)
- Modify: `src/toy/Ch4/CMakeLists.txt`

**Interfaces:**
- Consumes: `mlir_tablegen` with `-gen-op-interface-decls`/`-gen-op-interface-defs` for `ShapeInferenceInterface.td`
- Produces: `toyc-ch4` executable + `ToyCh4OpsIncGen` + `ToyCh4ShapeInferenceInterfaceIncGen` + `ToyCh4CombineIncGen` targets

- [ ] **Step 1: Copy Ch4 source files**

Run:
```powershell
New-Item -ItemType Directory -Path "src/toy/Ch4" -Force
Copy-Item -Recurse "3rd/llvm-project/mlir/examples/toy/Ch4/*" "src/toy/Ch4/"
```

- [ ] **Step 2: Adapt Ch4/CMakeLists.txt**

Create `src/toy/Ch4/CMakeLists.txt`:
```cmake
include_directories(include)
add_subdirectory(include)

set(LLVM_LINK_COMPONENTS
  Support
  )

set(LLVM_TARGET_DEFINITIONS mlir/ToyCombine.td)
mlir_tablegen(ToyCombine.inc -gen-rewriters)
add_public_tablegen_target(ToyCh4CombineIncGen)

add_toy_chapter(toyc-ch4
  toyc.cpp
  parser/AST.cpp
  mlir/MLIRGen.cpp
  mlir/Dialect.cpp
  mlir/ShapeInferencePass.cpp
  mlir/ToyCombine.cpp

  DEPENDS
  ToyCh4OpsIncGen
  ToyCh4ShapeInferenceInterfaceIncGen
  ToyCh4CombineIncGen
  )

include_directories(${CMAKE_CURRENT_BINARY_DIR})
include_directories(${CMAKE_CURRENT_BINARY_DIR}/include/)
target_link_libraries(toyc-ch4
  PRIVATE
    MLIRAnalysis
    MLIRCastInterfaces
    MLIRCallInterfaces
    MLIRFunctionInterfaces
    MLIRIR
    MLIRParser
    MLIRPass
    MLIRSideEffectInterfaces
    MLIRTransforms)
```

- [ ] **Step 3: Add Ch4 to src/toy root CMakeLists.txt**

Modify `src/toy/CMakeLists.txt` — add after `add_subdirectory(Ch3)`:
```cmake
add_subdirectory(Ch4)
```

- [ ] **Step 4: Commit**

```powershell
git add src/toy
git commit -m "feat: add Toy Ch4 with shape inference"
```

---

### Task 8: Copy Ch5 with lowering to affine loops

**Files:**
- Create: `src/toy/Ch5/` (copy of `3rd/llvm-project/mlir/examples/toy/Ch5/`)
- Modify: `src/toy/Ch5/CMakeLists.txt`

**Interfaces:**
- Consumes: MLIR lowering libraries (`MLIRRegisterAllDialects`, `MLIRRegisterAllExtensions`)
- Produces: `toyc-ch5` executable + TableGen targets

- [ ] **Step 1: Copy Ch5 source files**

Run:
```powershell
New-Item -ItemType Directory -Path "src/toy/Ch5" -Force
Copy-Item -Recurse "3rd/llvm-project/mlir/examples/toy/Ch5/*" "src/toy/Ch5/"
```

- [ ] **Step 2: Adapt Ch5/CMakeLists.txt**

Create `src/toy/Ch5/CMakeLists.txt`:
```cmake
include_directories(include)
add_subdirectory(include)

set(LLVM_LINK_COMPONENTS
  Support
  )

set(LLVM_TARGET_DEFINITIONS mlir/ToyCombine.td)
mlir_tablegen(ToyCombine.inc -gen-rewriters)
add_public_tablegen_target(ToyCh5CombineIncGen)

add_toy_chapter(toyc-ch5
  toyc.cpp
  parser/AST.cpp
  mlir/MLIRGen.cpp
  mlir/Dialect.cpp
  mlir/LowerToAffineLoops.cpp
  mlir/ShapeInferencePass.cpp
  mlir/ToyCombine.cpp

  DEPENDS
  ToyCh5ShapeInferenceInterfaceIncGen
  ToyCh5OpsIncGen
  ToyCh5CombineIncGen
  )

include_directories(${CMAKE_CURRENT_BINARY_DIR})
include_directories(${CMAKE_CURRENT_BINARY_DIR}/include/)
target_link_libraries(toyc-ch5
  PRIVATE
    MLIRAnalysis
    MLIRCallInterfaces
    MLIRCastInterfaces
    MLIRFunctionInterfaces
    MLIRIR
    MLIRParser
    MLIRPass
    MLIRRegisterAllDialects
    MLIRRegisterAllExtensions
    MLIRSideEffectInterfaces
    MLIRSupport
    MLIRTransforms
  )
```

- [ ] **Step 3: Add Ch5 to src/toy root CMakeLists.txt**

Modify `src/toy/CMakeLists.txt` — add after `add_subdirectory(Ch4)`:
```cmake
add_subdirectory(Ch5)
```

- [ ] **Step 4: Commit**

```powershell
git add src/toy
git commit -m "feat: add Toy Ch5 with lowering to affine"
```

---

### Task 9: Copy Ch6 and Ch7 with LLVM lowering + JIT

**Files:**
- Create: `src/toy/Ch6/` (copy of `3rd/llvm-project/mlir/examples/toy/Ch6/`)
- Create: `src/toy/Ch7/` (copy of `3rd/llvm-project/mlir/examples/toy/Ch7/`)
- Modify: `src/toy/Ch6/CMakeLists.txt`
- Modify: `src/toy/Ch7/CMakeLists.txt`

**Interfaces:**
- Consumes: JIT/LLVM lowering libraries and `LLVM_LINK_COMPONENTS` (`Core`, `Support`, `nativecodegen`, `OrcJIT`)
- Produces: `toyc-ch6`, `toyc-ch7` executables + TableGen targets

- [ ] **Step 1: Copy Ch6 source files**

Run:
```powershell
New-Item -ItemType Directory -Path "src/toy/Ch6" -Force
Copy-Item -Recurse "3rd/llvm-project/mlir/examples/toy/Ch6/*" "src/toy/Ch6/"
```

- [ ] **Step 2: Adapt Ch6/CMakeLists.txt**

Create `src/toy/Ch6/CMakeLists.txt`:
```cmake
if(NOT MLIR_ENABLE_EXECUTION_ENGINE)
  return()
endif()

include_directories(include)
add_subdirectory(include)

set(LLVM_LINK_COMPONENTS
  Core
  Support
  nativecodegen
  OrcJIT
  )

set(LLVM_TARGET_DEFINITIONS mlir/ToyCombine.td)
mlir_tablegen(ToyCombine.inc -gen-rewriters)
add_public_tablegen_target(ToyCh6CombineIncGen)

add_toy_chapter(toyc-ch6
  toyc.cpp
  parser/AST.cpp
  mlir/MLIRGen.cpp
  mlir/Dialect.cpp
  mlir/LowerToAffineLoops.cpp
  mlir/LowerToLLVM.cpp
  mlir/ShapeInferencePass.cpp
  mlir/ToyCombine.cpp

  DEPENDS
  ToyCh6ShapeInferenceInterfaceIncGen
  ToyCh6OpsIncGen
  ToyCh6CombineIncGen
  )

include_directories(${CMAKE_CURRENT_BINARY_DIR})
include_directories(${CMAKE_CURRENT_BINARY_DIR}/include/)
target_link_libraries(toyc-ch6
  PRIVATE
    MLIRAnalysis
    MLIRBuiltinToLLVMIRTranslation
    MLIRCallInterfaces
    MLIRCastInterfaces
    MLIRExecutionEngine
    MLIRFunctionInterfaces
    MLIRIR
    MLIRLLVMCommonConversion
    MLIRLLVMDialect
    MLIRLLVMToLLVMIRTranslation
    MLIRMemRefDialect
    MLIRParser
    MLIRPass
    MLIRRegisterAllDialects
    MLIRRegisterAllExtensions
    MLIRRegisterAllPasses
    MLIRSideEffectInterfaces
    MLIRSupport
    MLIRTargetLLVMIRExport
    MLIRTransforms
  )
```

- [ ] **Step 3: Copy and adapt Ch7**

Run:
```powershell
New-Item -ItemType Directory -Path "src/toy/Ch7" -Force
Copy-Item -Recurse "3rd/llvm-project/mlir/examples/toy/Ch7/*" "src/toy/Ch7/"
```

Create `src/toy/Ch7/CMakeLists.txt` identical to Task 9 Step 2, but replace all `Ch6` with `Ch7` in TableGen target names (`ToyCh7CombineIncGen`, `ToyCh7OpsIncGen`, `ToyCh7ShapeInferenceInterfaceIncGen`) and target name `toyc-ch7`.

- [ ] **Step 4: Add Ch6 and Ch7 to src/toy root CMakeLists.txt**

Modify `src/toy/CMakeLists.txt` — add after `add_subdirectory(Ch5)`:
```cmake
add_subdirectory(Ch6)
add_subdirectory(Ch7)
```

- [ ] **Step 5: Commit**

```powershell
git add src/toy
git commit -m "feat: add Toy Ch6 and Ch7 with LLVM lowering and JIT"
```

---

### Task 10: Build LLVM+MLIR and verify Toy targets

**Files:**
- No source changes (verification only)

**Interfaces:**
- Consumes: All previous tasks; `scripts/build-mlir.ps1`
- Produces: Working `build/` with all `toyc-ch*` executables

- [ ] **Step 1: Build LLVM+MLIR**

Run:
```powershell
pwsh scripts/build-mlir.ps1
```
Expected: Build completes (may take 20-40 minutes first time). Produces `llvm-build/lib/cmake/mlir/MLIRConfig.cmake`.

- [ ] **Step 2: Configure the Toy project**

Run:
```powershell
cmake -S . -B build -DMLIR_DIR="$pwd/llvm-build/lib/cmake/mlir" -G Ninja
```
Expected: Configures without error. `MLIRConfig.cmake` provides `LLVM_DIR` transitively.

- [ ] **Step 3: Build all Toy chapters**

Run:
```powershell
cmake --build build --target Toy
```
Expected: Builds `toyc-ch1` through `toyc-ch7`.

- [ ] **Step 4: Verify Ch1 executable works**

Run:
```powershell
& "build/bin/toyc-ch1.exe" -help
```
Expected: Prints usage help (toy compiler).

- [ ] **Step 5: Verify a dialect chapter (Ch2) works**

Run:
```powershell
& "build/bin/toyc-ch2.exe" -help
```
Expected: Prints usage including `-emit` options.

- [ ] **Step 6: Run a real Toy program through Ch5 (lowering)**

Run:
```powershell
& "build/bin/toyc-ch5.exe" "3rd/llvm-project/mlir/test/Examples/Toy/Ch5/transpose_transpose.toy" -emit=mlir-affine
```
Note: Verify the exact test file path exists first with `Get-ChildItem -Recurse "3rd/llvm-project/mlir/test/Examples/Toy"`. If the path differs, use a `.toy` file from the Ch1 test directory.
Expected: Prints affine-loop MLIR output.

- [ ] **Step 7: Incremental rebuild check**

Run:
```powershell
cmake --build build --target toyc-ch1
```
Expected: No-op (already built), confirming incremental build works.

---

## Self-Review Notes

- **Spec coverage:** All spec sections map to tasks — build script (Task 2), root CMake (Task 3), Toy source copy (Tasks 4-9), build verify (Task 10), gitignore (Task 1), submodule (Task 1), build dir organization (Tasks 1-3).
- **Placeholder scan:** No TBD/TODO. All CMake files contain full content. The only dynamic path is the test `.toy` file in Task 10 Step 6, which includes a verification fallback.
- **Type consistency:** All TableGen target names follow the original `ToyChN*IncGen` convention. `add_toy_chapter` macro defined once in Task 4 and reused in Tasks 5-9. Target names consistently `toyc-chN`.