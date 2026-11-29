@echo off
rem Kompilacja obu programow kompilatorem MSVC (Visual Studio 2022 lub nowszym).
rem Pliki wykonywalne trafiaja do folderu Exe obok folderu Source.
setlocal
cd /d "%~dp0"

where cl >nul 2>nul
if not errorlevel 1 goto compile

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto novs
set "VSDIR="
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if "%VSDIR%"=="" goto novs
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul
if errorlevel 1 goto novs

:compile
if not exist build\dokladny mkdir build\dokladny
if not exist build\aproksymacyjny mkdir build\aproksymacyjny
if not exist ..\Exe mkdir ..\Exe

cl /nologo /O2 /MT /W4 /std:c11 /D_CRT_SECURE_NO_WARNINGS /Icommon dokladny\main.c common\bignum.c common\instance.c common\output.c /Fobuild\dokladny\ /Fe..\Exe\dokladny.exe
if errorlevel 1 goto fail
cl /nologo /O2 /MT /W4 /std:c11 /D_CRT_SECURE_NO_WARNINGS /Icommon aproksymacyjny\main.c common\bignum.c common\instance.c common\output.c /Fobuild\aproksymacyjny\ /Fe..\Exe\aproksymacyjny.exe
if errorlevel 1 goto fail

echo.
echo Gotowe: ..\Exe\dokladny.exe i ..\Exe\aproksymacyjny.exe
exit /b 0

:novs
echo Nie znaleziono kompilatora MSVC. Uruchom ten plik z "Developer Command Prompt for VS"
echo albo zainstaluj Visual Studio z pakietem "Programowanie aplikacji klasycznych w C++".
exit /b 1

:fail
echo Kompilacja nie powiodla sie.
exit /b 1
