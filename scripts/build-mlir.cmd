@echo off
REM Alias for scripts\build-mlir-msvc.cmd (the default toolchain).
REM Usage: scripts\build-mlir.cmd [Debug|Release|...]
call "%~dp0build-mlir-msvc.cmd" %*
exit /b %errorlevel%
