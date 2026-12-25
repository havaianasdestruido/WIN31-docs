if "%1" == "" goto ERROR_INSTRUCTIONS
if "%1" == "/?" goto INSTRUCTIONS
if "%1" == "-?" goto INSTRUCTIONS
echo.
echo ***** Updating retail development Binaries from %1
echo.
ync "Did you run MKINF ?"
if errorlevel == 1 goto END_UPDATE
echo.
echo ***** Syncing to current Setup retail binaries in windev\retail.
echo.
ssync -f prtupd.inf dossetup.exe setup.exe dossetup.sym winsetup.sym apps.inf setup.inf control.inf
echo.
echo ***** Checking out Setup retail binaries from windev\retail.
echo.
out -f prtupd.inf dossetup.exe setup.exe dossetup.sym winsetup.sym apps.inf setup.inf control.inf
echo.
echo ***** Copying latest Setup retail binaries to windev\retail
echo.
copy  %1\dos\retail\dossetup.exe
copy  %1\dos\retail\dossetup.sym
copy  %1\win\retail\winsetup.sym
copy  %1\retail\setup.exe
copy  %1\setup.inf
copy  %1\control.inf
copy  %1\apps.inf
copy  %1\prtupd.inf
echo.
echo ***** Checking in latest Setup retail binaries to windev\retail.
echo.
in -foc"Update for pre-build testing"
goto END_UPDATE
:ERROR_INSTRUCTIONS
echo.
echo ERROR: You must specify the full path to where YOUR setup development
echo        sources reside.
:INSTRUCTIONS
echo.
echo USAGE: updatrtl setupdir
echo.
echo WHERE: "setupdir" is YOUR setup development directory.
echo.
echo N.B. You must run this batch file from YOUR "dev\windows\retail" directory.
echo.
echo      e.g. "D:\DEV\WINDOWS\RETAIL> updatrtl D:\apps\setup"
echo.
:END_UPDATE
@echo off
@echo on
