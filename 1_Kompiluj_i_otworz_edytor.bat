@echo off
setlocal
cd /d "%~dp0"

set "UE=%USERPROFILE%\Epic Games\UE_5.8"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" set "UE=C:\Program Files\Epic Games\UE_5.8"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" (
  echo Nie znaleziono Unreal Engine 5.8. Popraw sciezke UE w tym pliku.
  pause
  exit /b 1
)

echo ==============================================
echo  Tower Brawler - kompilacja kodu C++ (1-5 min)
echo ==============================================
call "%UE%\Engine\Build\BatchFiles\Build.bat" TowerBrawlerEditor Win64 Development -Project="%~dp0TowerBrawler.uproject" -WaitMutex
if errorlevel 1 (
  echo.
  echo ************************************************************
  echo  KOMPILACJA NIE POWIODLA SIE.
  echo  Przyczyna jest w czerwonych/ostatnich liniach powyzej.
  echo ************************************************************
  pause
  exit /b 1
)

echo Kompilacja OK - uruchamiam edytor...
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0TowerBrawler.uproject"
endlocal
