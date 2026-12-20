@echo off
setlocal enabledelayedexpansion

echo === CipherColecoVision Windows Build ===
if not exist build mkdir build
cd build

if defined VCPKG_ROOT (
    cmake -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" -DBUILD_HEADLESS_ONLY=ON -DCMAKE_BUILD_TYPE=Release ..
) else (
    cmake -DBUILD_HEADLESS_ONLY=ON -DCMAKE_BUILD_TYPE=Release ..
)
if errorlevel 1 exit /b 1

cmake --build . --config Release
if errorlevel 1 exit /b 1

ctest -C Release --output-on-failure
if errorlevel 1 exit /b 1
echo.
echo Build complete! Binary: build\Release\CipherColecoVision.exe
