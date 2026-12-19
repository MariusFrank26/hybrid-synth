@echo off
rem Publishes a release: release.bat 0.3.0
rem Sets the version, commits, tags v0.3.0 and pushes. GitHub Actions then builds the installers and attaches them
rem to a release; installed copies of Rodeo see it and offer the update (the repository must be public).
if "%1"=="" (echo usage: release.bat 0.3.0 & exit /b 1)
cd /d "%~dp0.."
powershell -NoProfile -Command "(Get-Content CMakeLists.txt) -replace 'project\(HybridPolySynth VERSION [0-9.]+\)','project(HybridPolySynth VERSION %1)' | Set-Content CMakeLists.txt"
git add -A
git commit -m "Release v%1"
git tag v%1
git push
git push origin v%1
echo Done. Watch the build under Actions; the release appears when it is finished.
