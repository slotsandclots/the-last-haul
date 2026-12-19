@echo off
setlocal
call "%~dp0Build Unreal.cmd"
if errorlevel 1 exit /b 1
set "UE=%USERPROFILE%\Epic Games\UE_5.9\Engine"
call "%UE%\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%~dp0LastHaul.uproject" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -package -archive -archivedirectory="%~dp0Builds" -unattended -utf8output -noeditor -nocompileeditor -NoUBA -map=/Engine/Maps/Entry
exit /b %errorlevel%
