@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul || goto missing
if defined JA_JUCE_SOURCE (
 cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DJA_JUCE_SOURCE=%JA_JUCE_SOURCE%"
) else (
 cmake -S . -B build -G "Visual Studio 17 2022" -A x64
)
if errorlevel 1 goto fail
cmake --build build --config Release --target checkEQ --parallel 2
if errorlevel 1 goto fail
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto fail
cmake --build build --config Release --target JAMEQ_VST3 --parallel 2
if errorlevel 1 goto fail
start "" "%CD%\build\JAMEQ_artefacts\Release\VST3"
echo JA M4-EQ listo.
pause
exit /b 0
:missing
echo CMake no esta disponible en PATH.
:fail
echo No se completo la compilacion. Revisa los mensajes anteriores.
pause
exit /b 1
