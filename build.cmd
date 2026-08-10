@echo off
REM Build script for LearnMLIR Toy project.
REM Prerequisites: Run scripts\build-mlir.cmd first to build LLVM+MLIR.
REM Usage: build.cmd [Debug|Release]  (default: Debug)

set BUILD_TYPE=Release
if not "%1"=="" set BUILD_TYPE=%1

call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 (
    echo Failed to load Visual Studio environment
    exit /b 1
)

cmake -S . -B build -DMLIR_DIR=llvm-build/lib/cmake/mlir -DCMAKE_BUILD_TYPE=%BUILD_TYPE% -G Ninja
if errorlevel 1 exit /b 1

cmake --build build
if errorlevel 1 exit /b 1

echo Build succeeded.
exit /b 0