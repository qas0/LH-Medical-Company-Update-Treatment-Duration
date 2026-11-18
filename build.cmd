@echo off
setlocal
pushd "%~dp0" || exit /b 1

if not exist build\ (
    mkdir build || goto failed
)
set "compilerOptions=-std=c++17 -Wall -Wextra -Wpedantic -Iapp"
set "sharedSources=app/console.cpp"

g++ %compilerOptions% main.cpp %sharedSources% -o build/lhm.exe || goto failed
g++ %compilerOptions% tests/startup_test.cpp %sharedSources% -o build/lhm_tests.exe || goto failed
build\lhm_tests.exe || goto failed

popd
exit /b 0

:failed
popd
exit /b 1
