@echo off
REM Builds the LearnMLIR project (not LLVM) with clang-cl + lld into build-clang\.
REM Prerequisite: LLVM+MLIR already installed in llvm-build\
REM   (run scripts\build-msvc.cmd or scripts\build-clang.cmd once, or when updating LLVM).
REM Usage: scripts\build-mlir-clang.cmd [Debug|Release|RelWithDebInfo|MinSizeRel]
REM        (default: Release)
REM
REM Note: this is the *project* build. scripts\build-clang.cmd builds LLVM itself.

REM clang-cl still needs the MSVC environment for the Windows SDK, MSVC headers,
REM libs and rc.exe, so vcvars must be loaded. The compiler/linker are selected
REM by build-mlir.ps1; do not set CC/CXX here.
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 exit /b 1

set BUILD_TYPE=Release
if not "%1"=="" set BUILD_TYPE=%1

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build-mlir.ps1" -Toolchain clang -BuildType %BUILD_TYPE%
exit /b %errorlevel%
