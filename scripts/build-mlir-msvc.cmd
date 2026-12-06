@echo off
REM Builds the LearnMLIR project (not LLVM) with MSVC into build\.
REM Prerequisite: LLVM+MLIR already installed in llvm-build\
REM   (run scripts\build-msvc.cmd or scripts\build-clang.cmd once, or when updating LLVM).
REM Usage: scripts\build-mlir-msvc.cmd [Debug|Release|RelWithDebInfo|MinSizeRel]
REM        (default: Release)
REM
REM scripts\build-mlir.cmd is an alias for this script (kept for compatibility).

call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 exit /b 1

set BUILD_TYPE=Release
if not "%1"=="" set BUILD_TYPE=%1

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build-mlir.ps1" -Toolchain msvc -BuildType %BUILD_TYPE%
exit /b %errorlevel%
