@echo off
setlocal
pushd "%~dp0" || exit /b 1

if not exist build\ (
    mkdir build || goto failed
)
set "compilerOptions=-std=c++17 -Wall -Wextra -Wpedantic -Iapp -Isrc"

g++ %compilerOptions% main.cpp -o build/lhm.exe || goto failed
if /i "%~1"=="app" goto done

g++ %compilerOptions% tests/test_main.cpp -o build/lhm_tests.exe || goto failed
build\lhm_tests.exe || goto failed

:done
popd
exit /b 0

:failed
popd
exit /b 1
