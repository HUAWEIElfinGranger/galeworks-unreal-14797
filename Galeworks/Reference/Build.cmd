@echo off
setlocal
if not defined UE59 (
 echo Set UE59 to the directory containing Engine first.
 exit /b 2
)
call "%UE59%\Engine\Build\BatchFiles\Build.bat" GaleworksEditor Win64 Development -Project="%~dp0Galeworks.uproject" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=3
exit /b %ERRORLEVEL%
