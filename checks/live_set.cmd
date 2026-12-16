@echo off
setlocal
if not exist "%~1" exit /b 2
set "r=%~dp0.."
cl /nologo /std:c11 /experimental:c11atomics /O2 /D_CRT_SECURE_NO_WARNINGS /I"%r%" /I"%r%\checks\win" "%r%\checks\live_set.c" "%r%\audio.c" "%r%\storage.c" "%r%\songbook.c" "%r%\clipview.c" "%r%\rack.c" "%r%\album.c" "%r%\pack.c" "%~f1" /Fe:live.exe /link /STACK:8388608
if errorlevel 1 exit /b 1
live.exe "%r%\examples" faults
if errorlevel 1 exit /b 1
live.exe "%r%\examples"
if errorlevel 1 exit /b 1
powershell -NoProfile -Command "python '%r%\checks\verify_set.py' Take-Side-A-118BPM-00001.wav (Get-FileHash mix.pcm).Hash; exit $LASTEXITCODE"
