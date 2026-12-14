@echo off
rem Builds everything with Clang under AddressSanitizer and UndefinedBehaviorSanitizer and
rem runs the tests, then the full soak with "soak" as the first argument.
rem Needs: a Visual Studio command prompt (vcvars64), and SIMANT_LLVM pointing at an
rem LLVM installation for x86_64-pc-windows-msvc. SIMANT_ASSETS as for tools/check.py.
rem Tests keep whole simulations on the stack; the sanitizer's red zones need a larger one.
if "%SIMANT_LLVM%"=="" (echo SIMANT_LLVM is not set & exit /b 2)
for /d %%v in ("%SIMANT_LLVM%\lib\clang\*") do set "SIMANT_RT=%%v\lib\windows"
set "PATH=%SIMANT_LLVM%\bin;%SIMANT_RT%;%PATH%"
set CXX=clang++
set CC=clang
set ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
set UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1
cd /d "%~dp0.."
cmake -S . -B build\check-san -G Ninja -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_POLICY_DEFAULT_CMP0141=NEW -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded ^
  -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL ^
  "-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer -g -D_CRT_SECURE_NO_WARNINGS" ^
  "-DCMAKE_EXE_LINKER_FLAGS=-Wl,/STACK:67108864" || exit /b 1
cmake --build build\check-san || exit /b 1
ctest --test-dir build\check-san --output-on-failure || exit /b 1
if /i "%1"=="soak" build\check-san\tests\engine_soak.exe
