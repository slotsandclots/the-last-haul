@echo off
setlocal
set "UE=%USERPROFILE%\Epic Games\UE_5.9\Engine"
call "%UE%\Build\BatchFiles\Build.bat" LastHaulEditor Win64 Development -Project="%~dp0LastHaul.uproject" -WaitMutex -NoHotReloadFromIDE -NoUBA
exit /b %errorlevel%
