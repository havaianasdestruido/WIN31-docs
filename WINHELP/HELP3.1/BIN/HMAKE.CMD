@echo off
: Front end for executing hmake.bat, the DOS batchfile.
:
IF NOT "%HELPDIR%" == "" GOTO DIRDEF
echo HELPDIR must be defined in your environment for the OS/2 versions
echo of the make and hmake batch files to work.
GOTO END

:DIRDEF
COPY %HELPDIR%\BIN\HMAKE.BAT %TMP%\HMAKE.CMD
CALL %TMP%\HMAKE.CMD protect %1 %2 %3 %4 %5 %6 %7 %8 %9
DEL %TMP%\HMAKE.CMD
:END
