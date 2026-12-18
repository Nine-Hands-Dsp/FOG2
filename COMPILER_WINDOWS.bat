@echo off
rem Fog Z (NINE HANDS | DSP) : compilation locale Windows, sans GitHub
rem Prerequis : Visual Studio 2022 (charge de travail "Developpement Desktop en C++"), CMake 3.22+, Git
rem JUCE 8.0.15 est telecharge automatiquement au premier lancement (ou : set JUCE_DIR=C:\chemin\vers\JUCE)
cd /d "%~dp0"
if defined JUCE_DIR (
  cmake -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_DIR="%JUCE_DIR%" || goto :err
) else (
  cmake -B build -G "Visual Studio 17 2022" -A x64 || goto :err
)
cmake --build build --config Release --parallel || goto :err
echo.
echo Done : build\FogZ_artefacts\Release\VST3\Fog Z.vst3
echo Copiez ce dossier dans C:\Program Files\Common Files\VST3\
pause
exit /b 0
:err
echo Echec de la compilation.
pause
exit /b 1
