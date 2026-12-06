@echo off
REM Build script for LearnMLIR Toy project.
REM Prerequisites: LLVM+MLIR must already be installed in llvm-build\
REM   (run scripts\build-msvc.cmd or scripts\build-clang.cmd once, or when updating LLVM).
REM Usage: build.cmd [Debug|Release|RelWithDebInfo|MinSizeRel] [msvc|clang]
REM        (default: Release, msvc)

set BUILD_TYPE=Release
if not "%1"=="" set BUILD_TYPE=%1

set TOOLCHAIN=msvc
if not "%2"=="" set TOOLCHAIN=%2

if /i "%TOOLCHAIN%"=="clang" (
    call "%~dp0scripts\build-mlir-clang.cmd" %BUILD_TYPE%
) else (
    call "%~dp0scripts\build-mlir-msvc.cmd" %BUILD_TYPE%
)
if errorlevel 1 exit /b %errorlevel%

echo Build succeeded.
exit /b 0
