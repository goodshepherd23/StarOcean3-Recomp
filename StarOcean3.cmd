@echo off
rem Star Ocean: Till the End of Time - build from your two discs, then play.
rem   double-click, or StarOcean3.cmd without anything behind it: setup in a window; once the game is built, it starts
rem   StarOcean3.cmd --prepare --disc1="D:\path\disc1.iso" --disc2="D:\path\disc2.iso"
rem   StarOcean3.cmd --play
rem   --data="folder" puts the build, saves and logs somewhere else than .\data
setlocal
rem StarOcean3-App.exe, the C++ version that can be downloaded ready-made, does all of it when it is here.
if not defined SO3_MAKE if exist "%~dp0StarOcean3-App.exe" goto app
rem The program is in scripts\src as C# source. The compiler that is part of Windows makes it here, on the first start and after an update:
rem scripts\bin\so3.exe for launchers and the command line, StarOcean3.exe with a window. bin\*.src are copies of what each was made from.
pushd "%~dp0scripts" || exit /b 1
set "SO3_FRESH=1"
set /a tries=0
set "one=so3"& set "exe=bin\so3.exe"
if "%~1"=="" set "one=window"& set "exe=..\StarOcean3.exe"

:look
set "old="
if not exist "%exe%" set "old=1"
for %%f in (src\*) do fc /b "%%f" "bin\%one%.src\%%~nxf" >nul 2>&1 || set "old=1"
if not defined old goto ready
if not exist bin md bin 2>nul
rem one at a time: a second start waits for the first
md bin\lock 2>nul && goto make
if not exist bin\lock goto failed
set /a tries+=1
if %tries% gtr 30 rd bin\lock 2>nul
ping -n 2 127.0.0.1 >nul
if %tries% gtr 40 goto failed
goto look

:make
set "csc=%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist "%csc%" set "csc=%SystemRoot%\Microsoft.NET\Framework\v4.0.30319\csc.exe"
if not exist "%csc%" echo The C# compiler of Windows is missing: "%csc%". Turn on ".NET Framework 4.8" under "Turn Windows features on or off".
set "how=/nologo /noconfig /optimize+ /warn:0 /utf8output /win32manifest:src\app.manifest /r:System.dll /r:System.Core.dll /r:System.Web.Extensions.dll /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll"
del bin\old*.exe >nul 2>&1
call :one so3 bin\so3.exe /target:exe
call :one window ..\StarOcean3.exe /target:winexe /define:WINDOW
rd bin\lock 2>nul
if not exist bin\%one%.src goto failed

:ready
popd
if defined SO3_MAKE exit /b 0
if "%~1"=="" start "" "%~dp0StarOcean3.exe" & exit /b 0
"%~dp0scripts\bin\so3.exe" %*
exit /b %errorlevel%

:app
if "%~1"=="" start "" "%~dp0StarOcean3-App.exe" & exit /b 0
"%~dp0StarOcean3-App.exe" %*
exit /b %errorlevel%

:failed
echo Setup could not make its own program from scripts\src. The lines above say why.
echo A virus scanner that stops it by mistake can be the reason, too. The C++ version from the download page needs none of this:
echo put StarOcean3-App.exe beside StarOcean3.cmd. https://github.com/goodshepherd23/StarOcean3-Recomp/releases
rem an earlier one still works
if exist "%exe%" goto ready
popd
if defined SO3_MAKE exit /b 1
if "%~1"=="" pause
exit /b 1

rem name, program, how: a program that is in use is only moved aside, which Windows allows
:one
if exist bin\%1.src rd /s /q bin\%1.src
"%csc%" %how% %3 %4 /out:bin\new-%1.exe src\*.cs || exit /b 1
if exist "%~2" move /y "%~2" bin\old-%1-%random%.exe >nul 2>&1
move /y bin\new-%1.exe "%~2" >nul || exit /b 1
md bin\%1.src && copy /b /y src\* bin\%1.src >nul
exit /b 0
