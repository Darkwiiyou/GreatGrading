@echo off
setlocal
cd /d "%~dp0"
if not defined DTML (
    for %%D in (".." "..\.." "..\..\..\..\..") do (
        if not defined DTML if exist "%%~fD\DirtTownModLoader\sdk\modloader.h" set "DTML=%%~fD\DirtTownModLoader"
    )
)
if not exist "%DTML%\tools\vsenv.bat" (
    echo Set DTML to your veilednet DirtTownModLoader checkout and try again.
    exit /b 1
)
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
call "%DTML%\tools\vsenv.bat" || exit /b 1
if not exist build mkdir build
set FLAGS=/nologo /std:c++20 /EHsc /O2 /MT /W4 /DNOMINMAX /I"%DTML%\sdk" /Fobuild\
cl %FLAGS% /LD grades.cpp /Fe:build\CustomGradeProfiles.dll || exit /b 1
cl %FLAGS% tests\checks.cpp /Fe:build\checks.exe || exit /b 1
build\checks.exe || exit /b 1
cl %FLAGS% /LD tests\native.cpp /Fe:build\probe.dll || exit /b 1
python -B package.py
exit /b %errorlevel%
