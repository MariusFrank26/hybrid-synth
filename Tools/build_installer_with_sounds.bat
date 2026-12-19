@echo off
rem Builds a Windows installer that also contains the factory sounds.
rem 1) On GitHub open the latest Actions run and download "Rodeo-Windows-VST3-and-Standalone", unzip it to a folder (it holds VST3\ and Standalone\).
rem 2) Install Inno Setup 6 (jrsoftware.org).
rem 3) Run:  Tools\build_installer_with_sounds.bat "C:\path\to\unzipped-artifact" "C:\Users\mariu\Dropbox\Synth Project\hybrid-synth\sounds"
rem The installer lands in installer-out\. Sounds go to C:\ProgramData\Newgen Circuits\Rodeo\Sounds and Rodeo finds them by itself.
if "%~2"=="" ( echo usage: %~nx0 ArtifactFolder SoundsFolder & exit /b 1 )
set ISCC="%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if not exist %ISCC% ( echo Inno Setup 6 not found & exit /b 1 )
for /f "tokens=3 delims= " %%v in ('findstr /r /c:"project(HybridPolySynth VERSION" CMakeLists.txt') do set RAW=%%v
set VER=%RAW:~0,-1%
%ISCC% "/DAppVersion=%VER%" "/DArtDir=%~1" "/DSoundsDir=%~2" Installer\Rodeo.iss
