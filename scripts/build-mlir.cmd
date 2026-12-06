@echo off
REM Wrapper that loads the Visual Studio environment then builds the LearnMLIR
REM project (not LLVM) against the install tree in llvm-build\.
REM Usage: scripts\build-mlir.cmd [Debug|Release]  (default: Release)
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 exit /b 1
set BUILD_TYPE=Release
if not "%1"=="" set BUILD_TYPE=%1
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build-mlir.ps1" -BuildType %BUILD_TYPE%
exit /b %errorlevel%
