@echo off
rem Rebuilds the character: Blender makes the FBX files, then Unreal imports them into Content/Character.
rem Close the Unreal editor first.
setlocal
set "ENGINE=C:\Users\Marau\Epic Games\UE_5.9\Engine"
set "BLENDER=C:\Bin\Blender 5.1\blender.exe"
set "PROJECT=%~dp0..\..\TutorialGame.uproject"

"%BLENDER%" --background --factory-startup --python-exit-code 1 --python "%~dp0build_character.py"
if errorlevel 1 exit /b 1

"%ENGINE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJECT%" -EnablePlugins=PythonScriptPlugin -run=pythonscript -script="%~dp0import_character.py" -AllowCommandletRendering -unattended -nosplash -stdout
if errorlevel 1 exit /b 1
