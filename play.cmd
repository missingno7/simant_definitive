@echo off
rem Builds and starts the game or a design prototype in a window.
rem   play.cmd            the baseline frontend
rem   play.cmd NAME       the prototype in prototypes\NAME (target simant_NAME)
rem   play.cmd NAME build build only, start nothing
rem Override the tool and library locations below by setting the variables beforehand.
setlocal
if "%SIMANT_ASSETS%"=="" set "SIMANT_ASSETS=D:\Prog\simant_recon\assets"
if "%SIMANT_MINGW%"=="" set "SIMANT_MINGW=C:\Qt\Tools\mingw1310_64\bin"
if "%SIMANT_CMAKE%"=="" set "SIMANT_CMAKE=C:\Qt\Tools\CMake_64\bin"
if "%SIMANT_SDL3%"=="" set "SIMANT_SDL3=C:\tools\sdl3-3.4.16-mingw\SDL3-3.4.16\x86_64-w64-mingw32"
if "%SIMANT_SDL3_TTF%"=="" set "SIMANT_SDL3_TTF=C:\tools\sdl3_ttf-3.2.2\mingw\SDL3_ttf-3.2.2\x86_64-w64-mingw32"
if not exist "%SIMANT_ASSETS%" (echo The original game files were not found at %SIMANT_ASSETS%. Set SIMANT_ASSETS. & exit /b 2)
set "PATH=%SIMANT_MINGW%;%SIMANT_CMAKE%;%PATH%"
set "TARGET=simant"
set "DIR=app"
if not "%~1"=="" (set "TARGET=simant_%~1" & set "DIR=prototypes\%~1")
cd /d "%~dp0"
if not exist build\play\CMakeCache.txt (
  cmake -S . -B build\play -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF "-DCMAKE_PREFIX_PATH=%SIMANT_SDL3%;%SIMANT_SDL3_TTF%" || exit /b 1
)
cmake --build build\play --target %TARGET% -j 8 || exit /b 1
if /i "%~2"=="build" exit /b 0
start "" "build\play\%DIR%\%TARGET%.exe"
