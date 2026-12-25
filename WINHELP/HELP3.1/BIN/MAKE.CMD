@echo off
: NEW make.cmd file for help project
:
: change to, or warn about, help root directory
:
IF NOT "%HELPDIR%" == "" GOTO DIRDEF
echo HELPDIR must be defined in your environment for the OS/2 versions
echo of the make and hmake batch files to work.
GOTO END

:DIRDEF
CD %HELPDIR%

: Sneaky, but hmake doea all the work. Only difference is that lack of
: HELPDIR warning above.
:
hmake %1 %2 %3 %4 %5 %6 %7 %8 %9
:END
