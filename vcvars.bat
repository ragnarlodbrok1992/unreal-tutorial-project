@echo off
REM If using this Yourself just point to proper .bat file
REM Creating more robust solution for two most common disks in Windows and folder (x86) and normal...

REM call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64

set "VCVARS_PATH1=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat"
echo Batch files are so fuckin stupid omg...
echo There is a difference between parsing script and setting up values and runtime execution? You cannot reassign
echo value to existing variables holy shit.
echo "%VCVARS_PATH1%" 

if exist "%VCVARS_PATH1%" (
  call "%VCVARS_PATH1%" x64
) else (
  set "VCVARS_PATH2=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"
  if exist "%VCVARS_PATH2%" (
    call "%VCVARS_PATH2%" x64
  ) else (
    echo Error: vcvarsall.bat not found on C: or D:
    exit /b 1
  )
)
