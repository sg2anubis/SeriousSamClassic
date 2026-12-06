@echo off
rem Make the Dreamcast disc from Windows. Options go to make_disc.ps1, e.g.
rem   make_disc.cmd -Name test3
rem   make_disc.cmd -Nightly
rem   make_disc.cmd -Nightly -Prepared
rem   make_disc.cmd -Data D:\DCprojects\SSData
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0make_disc.ps1" %*
exit /b %ERRORLEVEL%
