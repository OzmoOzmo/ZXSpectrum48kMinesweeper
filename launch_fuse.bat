@echo off
setlocal
set OUTPUT=%~dp0MSweep.tap
if not exist "%OUTPUT%" (
  echo ERROR: MSweep.tap not found in %~dp0
  exit /b 1
)
echo Launching Fuse with %OUTPUT%
fuse.exe "%OUTPUT%"
exit /b %ERRORLEVEL%
