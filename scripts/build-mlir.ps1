# Builds the LearnMLIR project itself against the MLIR install tree in llvm-build\.
# It does NOT build LLVM: run scripts\build-msvc.cmd or scripts\build-clang.cmd
# first (those compile LLVM and `cmake --install` it into llvm-build\).
#
# Prefer scripts\build-mlir.cmd, which loads the MSVC environment first. If you
# invoke this file directly, make sure vcvars64 has already been applied.
param(
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$BuildType = "Release",

    # Skip the (idempotent) configure step and only invoke `cmake --build`.
    [switch]$NoConfigure
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

# LLVM/MLIR install tree (produced by scripts\build-msvc.cmd or build-clang.cmd).
$llvmInstall = Join-Path $root "llvm-build"
# This project's own build directory.
$buildDir = Join-Path $root "build"

$mlirConfig = Join-Path $llvmInstall "lib/cmake/mlir/MLIRConfig.cmake"
if (-not (Test-Path $mlirConfig)) {
    Write-Error "MLIR install not found at $llvmInstall. Run scripts\build-msvc.cmd or scripts\build-clang.cmd first."
    exit 1
}

if (-not $NoConfigure) {
    cmake -S $root -B $buildDir -G Ninja `
        "-DCMAKE_BUILD_TYPE=$BuildType" `
        -DMLIR_DIR="$llvmInstall/lib/cmake/mlir" `
        -DLLVM_DIR="$llvmInstall/lib/cmake/llvm"

    if ($LASTEXITCODE -ne 0) {
        Write-Error "CMake configure failed"
        exit $LASTEXITCODE
    }
}

cmake --build $buildDir

exit $LASTEXITCODE
