@echo off
setlocal
cd /d "%~dp0"

set "UE=%USERPROFILE%\Epic Games\UE_5.8"
if not exist "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE=C:\Program Files\Epic Games\UE_5.8"

if not exist "%~dp0Binaries\Win64\UnrealEditor-TowerBrawler.dll" (
  echo Najpierw uruchom 1_Kompiluj_i_otworz_edytor.bat
  pause
  exit /b 1
)

start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0TowerBrawler.uproject" -game -windowed -ResX=1600 -ResY=900
endlocal
