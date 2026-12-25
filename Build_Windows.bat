@echo off
setlocal
cd /d "%~dp0"
echo EWI WAV Loader Synth - Windows x64 VST3
where cmake >nul 2>nul
if errorlevel 1 (
  echo CMake 3.22+ not found. Install CMake and add it to PATH.
  goto fail
)
if not exist JUCE\CMakeLists.txt (
  where git >nul 2>nul
  if errorlevel 1 (
    echo Git not found. Install Git or place JUCE 8.0.6 in the JUCE folder.
    goto fail
  )
)
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto fail
cmake --build build --config Release --target EWIWavLoader_VST3 ewi_dsp_tests --parallel
if errorlevel 1 goto fail
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto fail
echo.
echo Build succeeded. VST3 package:
echo "%CD%\build\EWIWavLoader_artefacts\Release\VST3\EWI WAV Loader Synth.vst3"
echo Copy the entire .vst3 folder to C:\Program Files\Common Files\VST3
pause
exit /b 0
:fail
echo.
echo Build failed. See the messages above and README_DE.md.
pause
exit /b 1
