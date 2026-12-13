@echo off
setlocal
set "UE=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" set "UE=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" (
 echo UE 5.9 not found. Check the path in Build59.cmd.
 pause
 exit /b 1
)
call "%UE%\Engine\Build\BatchFiles\Build.bat" NagiEditor Win64 Development -Project="%~dp0Nagi.uproject" -WaitMutex -architecture=x64
if errorlevel 1 (
 echo Build failed. See %LOCALAPPDATA%\UnrealBuildTool\Log.txt
 pause
 exit /b 1
)
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Nagi.uproject"
