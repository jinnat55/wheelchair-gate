@echo off
rem Windows: open cmd, run  C:\Users\YOU\qnx800\qnxsdp-env.bat  first, then this file.
cd /d %~dp0\..\qnx
where qcc >nul 2>nul || (echo qcc not found - run qnxsdp-env.bat first & exit /b 1)
if not exist bin mkdir bin
for %%P in (wc_joy wc_safety wc_drive wc_motor wc_naive wc_ctl wc_super) do (
  qcc -Vgcc_ntox86_64 -O2 -Wall -I..\core -o bin\%%P %%P.c ..\core\wc_core.c -lm || exit /b 1
)
dir bin
