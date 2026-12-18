@echo off
rem Build Petal Sketch (VST3 + Standalone) for Windows x64.
rem Requires: Visual Studio 2022 (Desktop development with C++) and CMake.
setlocal
cd /d %~dp0

cmake -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto :fail

cmake --build build --config Release
if errorlevel 1 goto :fail

echo.
echo Build finished:
echo   build\PetalSketch_artefacts\Release\VST3\Petal Sketch.vst3
echo   build\PetalSketch_artefacts\Release\Standalone\Petal Sketch.exe
echo.
echo Copy the .vst3 folder to C:\Program Files\Common Files\VST3\ to use it in your DAW.
goto :end

:fail
echo Build failed. Check that Visual Studio 2022 and CMake are installed.
exit /b 1

:end
endlocal
