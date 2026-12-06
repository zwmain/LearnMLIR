@echo off
REM Build script for LearnMLIR Toy project.
REM Prerequisites: LLVM+MLIR must already be installed in llvm-build\
REM   (run scripts\build-msvc.cmd or scripts\build-clang.cmd once, or when updating LLVM).
REM Usage: build.cmd [Debug|Release]  (default: Release)
REM Thin wrapper around scripts\build-mlir.cmd.

call "%~dp0scripts\build-mlir.cmd" %1
if errorlevel 1 exit /b %errorlevel%

echo Build succeeded.
exit /b 0
