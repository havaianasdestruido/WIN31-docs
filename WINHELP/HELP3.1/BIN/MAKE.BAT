@echo off
: NEW make.bat file for help project
:
: change to, or warn about, help root directory
:
IF NOT "%H31DIR%" == "" SET HELPDIR=%H31DIR%
IF NOT "%HELPDIR%" == "" GOTO DIRDEF
echo HELPDIR not defined. Assuming current directory:
:DIRDEF
CD %HELPDIR%

: Sneaky, but hmake doea all the work. Only difference is that lack of
: HELPDIR warning above.
:
hmake %1 %2 %3 %4 %5 %6 %7 %8 %9
