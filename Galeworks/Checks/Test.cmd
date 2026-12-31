@echo off
setlocal
pushd "%~dp0"
where cl.exe >nul 2>&1
if errorlevel 1 (
 echo Open the x64 Native Tools Command Prompt and retry.
 exit /b 2
)
if not exist Local mkdir Local
set "RULES=..\Reference\Source\Galeworks"
if /i "%~1"=="starter" set "RULES=..\Starter\Source\GaleKit"
cl.exe /nologo /std:c++20 /EHsc /W4 /WX /fp:precise /I "%RULES%" Trial.cpp /Fo"Local\Trial.obj" /Fe"Local\Trial.exe"
if errorlevel 1 exit /b 3
Local\Trial.exe
set ret=%errorlevel%
popd
exit /b %ret%
