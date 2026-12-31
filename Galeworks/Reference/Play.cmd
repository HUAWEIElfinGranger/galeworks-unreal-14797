@echo off
setlocal
if not exist "%UE59%\Engine\Binaries\Win64\UnrealEditor.exe" exit /b 2
"%UE59%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Galeworks.uproject" -game -windowed -ResX=1440 -ResY=810 -nosplash -NoScreenMessages -NoSound %*
exit /b %ERRORLEVEL%
