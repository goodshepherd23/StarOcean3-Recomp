@echo off
rem Star Ocean: Till the End of Time - build from your two discs, then play.
rem   StarOcean3.cmd --prepare --disc1="D:\path\disc1.iso" --disc2="D:\path\disc2.iso"
rem   StarOcean3.cmd [--play]
rem   --data="folder" puts the build, saves and logs somewhere else than .\data
setlocal
rem a PowerShell 7 window passes its own module folders on, which Windows PowerShell cannot use
set "PSModulePath="
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\launch.ps1" %*
exit /b %errorlevel%
