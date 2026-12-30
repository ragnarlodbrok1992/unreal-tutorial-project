@echo off
setlocal
set "ENGINE=C:\Users\Marau\Epic Games\UE_5.9\Engine"
set "PROJECT=%~dp0TutorialGame.uproject"

call "%ENGINE%\Build\BatchFiles\Build.bat" TutorialGameEditor Win64 Development -Project="%PROJECT%" -WaitMutex
if errorlevel 1 exit /b 1

"%ENGINE%\Binaries\Win64\UnrealEditor.exe" "%PROJECT%" "/Engine/Maps/Entry?game=/Script/Main.CubeGameMode" -game -windowed -ResX=1280 -ResY=720 -log
