@echo off
setlocal
set "UE=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" set "UE=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" (
 echo UE 5.9 not found. Check the path in Play4K.cmd.
 pause
 exit /b 1
)
if not exist "%~dp0SourceArt\Atoll06.bin" (echo Missing SourceArt\Atoll06.bin & pause & exit /b 1)
for %%M in (ReefTint Garden051 Water051 Sand051 Rock060 Bubble051 Rays051 WaterMid051 WaterLow051) do (
 if not exist "%~dp0Content\Nagi\M_%%M.uasset" (
  echo Missing M_%%M. Run Build59.cmd first, wait for shader compilation and save all assets.
  pause
  exit /b 1
 )
)
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Nagi.uproject" -game -windowed -borderless -ResX=3840 -ResY=2160 -ExecCmds="t.MaxFPS 120"
