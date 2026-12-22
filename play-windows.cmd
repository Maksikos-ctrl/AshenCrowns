@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul || goto :missing
where ctest >nul 2>nul || goto :missing
if not defined VCPKG_ROOT set "VCPKG_ROOT=C:\vcpkg"
if not exist "%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" goto :missing
cmake -S . -B build-windows -A x64 "-DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows || goto :failed
cmake --build build-windows --config Release --parallel 4 || goto :failed
pushd build-windows
ctest -C Release --output-on-failure
if errorlevel 1 (
  popd
  goto :failed
)
popd
"build-windows\Release\AshenCrowns.exe"
if errorlevel 1 goto :failed
exit /b 0
:missing
echo Requires Visual Studio with Desktop development with C++, CMake, and vcpkg with sdl2:x64-windows.
echo Set VCPKG_ROOT to the vcpkg folder. See README.md.
:failed
pause
exit /b 1
