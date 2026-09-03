@echo off
setlocal

pushd "%~dp0..\output\rom\6502" || exit /b 1
if not exist src mklink /J src "%~dp0..\src" >nul
if not exist output mklink /J output "%~dp0..\output" >nul

cl65 %*
set "EXITCODE=%ERRORLEVEL%"
popd
exit /b %EXITCODE%
