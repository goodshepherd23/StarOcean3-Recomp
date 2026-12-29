@echo off
rem Makes StarOcean3-App.exe with Visual Studio's C++ compiler: run it in an "x64 Native Tools Command Prompt". build.cmd <folder for the result>
rem /Brepro: the same source gives the same file, byte for byte.
setlocal
set "to=%~f1"
if "%to%"=="" set "to=%~dp0"
pushd "%~dp0"
set "tmpdir=%TEMP%\so3app%random%"
md "%tmpdir%"
rc /nologo /fo "%tmpdir%\app.res" app.rc && cl /nologo /std:c++20 /utf-8 /DUNICODE /D_UNICODE /O2 /GL /MT /EHsc /W4 /guard:cf /Brepro /Fo"%tmpdir%\\" *.cpp "%tmpdir%\app.res" /Fe"%to%\StarOcean3-App.exe" /link /LTCG /Brepro /guard:cf /CETCOMPAT /SUBSYSTEM:WINDOWS /MANIFEST:NO user32.lib gdi32.lib shell32.lib comdlg32.lib comctl32.lib advapi32.lib winhttp.lib bcrypt.lib ole32.lib
set "code=%errorlevel%"
rd /s /q "%tmpdir%"
popd
exit /b %code%
