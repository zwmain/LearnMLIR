@echo off
setlocal

REM ---------------------------------------------------------------------------
REM LLVM/MLIR Release+Asserts build using MSVC (Visual Studio 18 / MSVC 2026)
REM Builds into build-llvm\ then installs into llvm-build\.
REM Run this only when you need to (re)build LLVM/MLIR itself.
REM ---------------------------------------------------------------------------

set "ROOT=%~dp0.."
set BUILD_DIR=%ROOT%\build-llvm
set INSTALL_DIR=%ROOT%\llvm-build

set NINJA_PATH=C:\Program Files\ninja
if not exist "%NINJA_PATH%\ninja.exe" (
  echo [ERROR] ninja not found at %NINJA_PATH%\ninja.exe
  exit /b 1
)
set "PATH=%NINJA_PATH%;%PATH%"

set VCVARS="C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
if not exist %VCVARS% (
  echo [ERROR] vcvars64.bat not found at %VCVARS%
  exit /b 1
)
call %VCVARS% >nul
if errorlevel 1 exit /b %errorlevel%

REM NOTE: 'bolt' is intentionally omitted -- BOLT only supports ELF targets
REM (X86-64 / AArch64), see bolt/README.md, and is useless on Windows.
cmake -S "%ROOT%\3rd\llvm-project\llvm" -B "%BUILD_DIR%" ^
  -G Ninja ^
  -DCMAKE_CXX_FLAGS="/utf-8 /Zm1000" ^
  -DLLVM_ENABLE_PROJECTS="clang;clang-tools-extra;cross-project-tests;lld;lldb;mlir;polly" ^
  -DLLVM_ENABLE_RUNTIMES="openmp;compiler-rt;libc" ^
  -DLLVM_BUILD_EXAMPLES=ON ^
  -DLLVM_TARGETS_TO_BUILD="Native" ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DLLVM_ENABLE_ASSERTIONS=ON ^
  -DLLVM_ENABLE_PDB=ON ^
  -DLLVM_PARALLEL_LINK_JOBS=8 ^
  -DLLVM_INSTALL_UTILS=ON ^
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

if errorlevel 1 exit /b %errorlevel%

cmake --build "%BUILD_DIR%" -- -j16

if errorlevel 1 exit /b %errorlevel%

cmake --install "%BUILD_DIR%" --prefix "%INSTALL_DIR%"

if errorlevel 1 exit /b %errorlevel%
