# Builds the LearnMLIR project itself against the MLIR install tree in llvm-build\.
# It does NOT build LLVM: run scripts\build-msvc.cmd or scripts\build-clang.cmd
# first (those compile LLVM and `cmake --install` it into llvm-build\).
#
# Prefer one of the .cmd wrappers, which load the MSVC environment first:
#   scripts\build-mlir-msvc.cmd   (default)  -> build\
#   scripts\build-mlir-clang.cmd             -> build-clang\
# If you invoke this file directly, make sure vcvars64 has already been applied.
#
# Both toolchains produce objects compatible with the Release MSVC-ABI LLVM in
# llvm-build\, so the same install tree serves both. They do need separate build
# directories though, since the compiler is baked into the CMake cache.
param(
    [ValidateSet("msvc", "clang")]
    [string]$Toolchain = "msvc",

    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$BuildType = "Release",

    # Override the default build directory for the selected toolchain.
    [string]$BuildDir,

    # Skip the (idempotent) configure step and only invoke `cmake --build`.
    [switch]$NoConfigure
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

# LLVM/MLIR install tree (produced by scripts\build-msvc.cmd or build-clang.cmd).
$llvmInstall = Join-Path $root "llvm-build"

if (-not $BuildDir) {
    # Keep the MSVC output in build\ for the existing launch configurations.
    $BuildDir = if ($Toolchain -eq "clang") { "build-clang" } else { "build" }
}
$buildDir = Join-Path $root $BuildDir

$mlirConfig = Join-Path $llvmInstall "lib/cmake/mlir/MLIRConfig.cmake"
if (-not (Test-Path $mlirConfig)) {
    Write-Error "MLIR install not found at $llvmInstall. Run scripts\build-msvc.cmd or scripts\build-clang.cmd first."
    exit 1
}

# clang-cl needs its own bin dir on PATH (clang-cl.exe, lld-link.exe).
$toolchainArgs = @()
if ($Toolchain -eq "clang") {
    $clangBin = "C:\Program Files\LLVM\bin"
    if (-not (Test-Path (Join-Path $clangBin "clang-cl.exe"))) {
        Write-Error "clang-cl.exe not found at $clangBin"
        exit 1
    }
    if (-not (Test-Path (Join-Path $clangBin "lld-link.exe"))) {
        Write-Error "lld-link.exe not found at $clangBin"
        exit 1
    }
    $env:PATH = "$clangBin;$env:PATH"
    $toolchainArgs = @(
        "-DCMAKE_C_COMPILER=clang-cl.exe",
        "-DCMAKE_CXX_COMPILER=clang-cl.exe",
        "-DCMAKE_LINKER=lld-link.exe",
        "-DLLVM_ENABLE_LLD=ON"
    )
}

if (-not $NoConfigure) {
    $configureArgs = @(
        "-S", $root,
        "-B", $buildDir,
        "-G", "Ninja",
        "-DCMAKE_BUILD_TYPE=$BuildType",
        "-DMLIR_DIR=$llvmInstall/lib/cmake/mlir",
        "-DLLVM_DIR=$llvmInstall/lib/cmake/llvm"
    ) + $toolchainArgs

    cmake @configureArgs

    if ($LASTEXITCODE -ne 0) {
        Write-Error "CMake configure failed"
        exit $LASTEXITCODE
    }
}

cmake --build $buildDir

exit $LASTEXITCODE
