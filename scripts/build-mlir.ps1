$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$llvmSrc = Join-Path $root "3rd/llvm-project/llvm"
$buildDir = Join-Path $root "llvm-build"

if (-not (Test-Path $llvmSrc)) {
    Write-Error "LLVM source not found at $llvmSrc"
    exit 1
}

# Ensure submodule is initialized
git -C $root submodule update --init --recursive 2>$null

cmake -S $llvmSrc -B $buildDir -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DLLVM_ENABLE_PROJECTS=mlir `
  -DLLVM_TARGETS_TO_BUILD=Native `
  -DLLVM_INCLUDE_TESTS=OFF `
  -DLLVM_INCLUDE_EXAMPLES=OFF `
  -DLLVM_INSTALL_UTILS=ON

cmake --build $buildDir