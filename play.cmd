@echo off
rem Run play.cmd to build and start SimAnt, or play.cmd build to build only.
if not "%~2"=="" goto usage
if not "%~1"=="" if /i not "%~1"=="build" goto usage
rem Override the tool and library locations below by setting the variables beforehand.
setlocal
if "%SIMANT_ASSETS%"=="" set "SIMANT_ASSETS=D:\Prog\simant_recon\assets"
if "%SIMANT_MINGW%"=="" set "SIMANT_MINGW=C:\Qt\Tools\mingw1310_64\bin"
if "%SIMANT_CMAKE%"=="" set "SIMANT_CMAKE=C:\Qt\Tools\CMake_64\bin"
if "%SIMANT_SDL3%"=="" set "SIMANT_SDL3=C:\tools\sdl3-3.4.16-mingw\SDL3-3.4.16\x86_64-w64-mingw32"
if "%SIMANT_SDL3_TTF%"=="" set "SIMANT_SDL3_TTF=C:\tools\sdl3_ttf-3.2.2\mingw\SDL3_ttf-3.2.2\x86_64-w64-mingw32"
if not exist "%SIMANT_ASSETS%" (echo The original game files were not found at %SIMANT_ASSETS%. Set SIMANT_ASSETS. & exit /b 2)
set "PATH=%SIMANT_MINGW%;%SIMANT_CMAKE%;%PATH%"
cd /d "%~dp0"
cmake -S . -B build\play -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF "-DCMAKE_PREFIX_PATH=%SIMANT_SDL3%;%SIMANT_SDL3_TTF%" || exit /b 1
cmake --build build\play --target simant -j 8 || exit /b 1
if /i "%~1"=="build" exit /b 0
start "" "build\play\app\simant.exe"
exit /b 0
:usage
echo Usage: play.cmd [build]
exit /b 2
