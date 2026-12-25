@echo off
setlocal
cd /d "%~dp0"
title Tower Brawler - budowanie gry dla znajomych

set "UE=%USERPROFILE%\Epic Games\UE_5.8"
if not exist "%UE%\Engine\Build\BatchFiles\RunUAT.bat" set "UE=C:\Program Files\Epic Games\UE_5.8"
if not exist "%UE%\Engine\Build\BatchFiles\RunUAT.bat" (
  echo Nie znaleziono Unreal Engine 5.8. Popraw sciezke UE w tym pliku.
  pause
  exit /b 1
)

tasklist /fi "imagename eq UnrealEditor.exe" 2>nul | find /i "UnrealEditor.exe" >nul
if not errorlevel 1 (
  echo Zamknij najpierw edytor Unreala i gre, a potem uruchom ten plik jeszcze raz.
  pause
  exit /b 1
)

set "OUT=%~dp0Gotowa_gra"
set "GAME=%OUT%\TowerBrawler"
set "ZIP=%OUT%\TowerBrawler_Windows.zip"
set "uebp_LogFolder=%~dp0Saved\Logi_budowania"

echo ==============================================================
echo  Tower Brawler - samodzielna gra (bez Unreala)
echo  Pierwszy raz trwa dlugo, licz okolo 10-40 minut.
echo  Nie zamykaj tego okna.
echo ==============================================================

if exist "%OUT%\Windows" rmdir /s /q "%OUT%\Windows"
if exist "%GAME%" rmdir /s /q "%GAME%"
if exist "%GAME%" (
  echo Nie moge usunac poprzedniej wersji. Zamknij gre i foldery Gotowa_gra.
  pause
  exit /b 1
)

call "%UE%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%~dp0TowerBrawler.uproject" -noP4 -utf8output -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -prereqs -nodebuginfo -package -archive -archivedirectory="%OUT%"
if errorlevel 1 goto :blad
if not exist "%OUT%\Windows\TowerBrawler.exe" goto :blad

echo.
echo Dokladam grafiki i dzwieki...
robocopy "%~dp0GameArt" "%OUT%\Windows\TowerBrawler\GameArt" /E /NFL /NDL /NJH /NJS /NP >nul
if errorlevel 8 goto :blad
robocopy "%~dp0GameSounds" "%OUT%\Windows\TowerBrawler\GameSounds" /E /NFL /NDL /NJH /NJS /NP >nul
if errorlevel 8 goto :blad
if not exist "%OUT%\Windows\TowerBrawler\GameArt\Arkusze\spis.txt" goto :blad
copy /y "%~dp0docs\CZYTAJ_TO.txt" "%OUT%\Windows\CZYTAJ_TO.txt" >nul
del /q "%OUT%\Windows\Manifest_*.txt" 2>nul
ren "%OUT%\Windows" TowerBrawler
if not exist "%GAME%\TowerBrawler.exe" goto :blad

echo Pakuje do ZIP...
if exist "%ZIP%" del /q "%ZIP%"
"%SystemRoot%\System32\tar.exe" -a -c -f "%ZIP%" -C "%OUT%" TowerBrawler
if errorlevel 1 goto :blad

echo.
echo ==============================================================
echo  GOTOWE!
echo  Plik dla znajomych: Gotowa_gra\TowerBrawler_Windows.zip
for %%F in ("%ZIP%") do echo  Rozmiar: %%~zF bajtow
echo.
echo  Zanim wyslesz, sprawdz gre u siebie:
echo  Gotowa_gra\TowerBrawler\TowerBrawler.exe
echo ==============================================================
start "" explorer "%OUT%"
pause
exit /b 0

:blad
echo.
echo **************************************************************
echo  NIE UDALO SIE.
echo  Przyczyna jest w ostatnich liniach powyzej, tych z "Error".
echo  Pelny zapis: Saved\Logi_budowania
echo **************************************************************
pause
exit /b 1
