@echo off
REM Wrapper that loads the Visual Studio environment then runs the MLIR build.
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 exit /b 1
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build-mlir.ps1"
exit /b %errorlevel%