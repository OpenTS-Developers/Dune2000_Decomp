@echo off
rem Build the MSS32 import library and the DPLAYX ordinal-4 lobby import library.
rem Legacy IDE pre-link compatibility helper; requires the parent workspace checked VC5 wrapper.
rem usage: sdk\build.bat [output directory, default Build\Game\sdk]
setlocal
set "DUNE_VC5_WRAPPER=%~dp0..\..\..\toolkit\vc5.ps1"
set SDK=%~dp0
set OUT=%~1
if "%OUT%"=="" set OUT=Build\Game\sdk
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%DUNE_VC5_WRAPPER%" -Check || goto failed
if not exist "%OUT%" mkdir "%OUT%"
rem lib\dplay.h and lib\dplobby.h come from the installed VC6 headers (vc6-headers), staged beside the output.
set "VC6INC=%~dp0..\..\..\local\toolchains\vc6\VC98\Include"
if not exist "%OUT%\include\lib" mkdir "%OUT%\include\lib"
copy /y "%VC6INC%\DPLAY.H" "%OUT%\include\lib\dplay.h" >nul || goto failed
copy /y "%VC6INC%\DPLOBBY.H" "%OUT%\include\lib\dplobby.h" >nul || goto failed

for %%L in (mss32 dplayx_lobby) do (
	powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%DUNE_VC5_WRAPPER%" cl /nologo /c /Od /Z7 /I"%SDK%..\code" /I"%OUT%\include" /Fo"%OUT%\%%L_hint.obj" "%SDK%%%L_hint.cpp" || goto failed
	powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%DUNE_VC5_WRAPPER%" lib /nologo /machine:I386 /def:"%SDK%%%L.def" /out:"%OUT%\%%L.lib" "%OUT%\%%L_hint.obj" || goto failed
)
exit /b 0

:failed
echo sdk\build.bat: failed
exit /b 1
