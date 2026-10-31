@echo off
setlocal

pushd "%~dp0..\output\rom\6502" || exit /b 1
if not exist src mklink /J src "%~dp0..\src" >nul
if not exist output mklink /J output "%~dp0..\output" >nul

set "CL65_EXE=cl65"
if defined JRE8BOS_TOOLROOT if exist "%JRE8BOS_TOOLROOT%\cc65\bin\cl65.exe" set "CL65_EXE=%JRE8BOS_TOOLROOT%\cc65\bin\cl65.exe"
if not defined JRE8BOS_TOOLROOT if exist "C:\JRE8BOS-Tools\cc65\bin\cl65.exe" set "CL65_EXE=C:\JRE8BOS-Tools\cc65\bin\cl65.exe"

"%CL65_EXE%" %*
set "EXITCODE=%ERRORLEVEL%"
popd
exit /b %EXITCODE%
