@echo off
rem Packs the factory sounds for Mac testers (without your User folder).
rem Usage: Tools\make_mac_sounds_zip.bat "C:\Users\mariu\Dropbox\Synth Project\hybrid-synth\sounds"
rem Result: Rodeo-Sounds-Mac.zip next to this repo. Send it with the Mac installer (.pkg from GitHub Actions).
if "%~1"=="" ( echo usage: %~nx0 SoundsFolder & exit /b 1 )
cd /d "%~dp0.."
set W=%TEMP%\rodeo_mac_sounds
rmdir /s /q "%W%" 2>nul
mkdir "%W%\Rodeo Sounds\Sounds"
robocopy "%~1" "%W%\Rodeo Sounds\Sounds" /E /XD User /XF manifest_backup* *.bak >nul
(
echo #!/bin/bash
echo cd "$(dirname "$0")"
echo DEST="$HOME/Library/Application Support/Newgen Circuits/Rodeo/Sounds"
echo mkdir -p "$DEST" ^&^& cp -R Sounds/. "$DEST/" ^&^& echo "Rodeo sounds installed. Restart your DAW."
) > "%W%\Rodeo Sounds\install_sounds.sh"
(
echo 1. Unzip this folder.
echo 2. Open Terminal, type:  bash   ^(with a space^) and drag install_sounds.sh into the window, press Enter.
echo    Or drag the Sounds folder by hand into  ~/Library/Application Support/Newgen Circuits/Rodeo/
echo 3. Install the Rodeo .pkg and restart your DAW.
) > "%W%\Rodeo Sounds\READ ME.txt"
if exist Rodeo-Sounds-Mac.zip del Rodeo-Sounds-Mac.zip
tar -a -c -f Rodeo-Sounds-Mac.zip -C "%W%" "Rodeo Sounds"
echo Done: Rodeo-Sounds-Mac.zip
