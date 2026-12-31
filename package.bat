@echo off
setlocal
set "ENGINE=C:\Users\Marau\Epic Games\UE_5.9\Engine"
set "PROJECT=%~dp0TutorialGame.uproject"
set "OUTPUT=%~dp0Saved\Packaged"

call "%ENGINE%\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%PROJECT%" -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory="%OUTPUT%"
if errorlevel 1 exit /b 1

echo.
echo Packaged game: "%OUTPUT%\Windows\TutorialGame.exe"
