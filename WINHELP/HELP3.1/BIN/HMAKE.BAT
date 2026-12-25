@echo off
: NEW hmake.bat file for help project

set REDIRFIL=
del %TMP%\pwb.shl >%TMP%\hmake.tmp

: Check for existance of include files
:
IF EXIST %INIT%\help31.opt GOTO OPTOK
echo #	>%INIT%\help31.opt
:OPTOK

IF EXIST %INIT%\help31.tgt GOTO TGTOK
echo #	>%INIT%\help31.tgt
:TGTOK

: process any arguments we know about
:
:argumentloop

if NOT "%1" == "-h" GOTO NOTH

: -h: Provide some help on usage of the batch file
:
cls
echo Usage:
echo.
echo   [h]make [-h] [-o logfile] [special flags] [params]
echo.
echo CD's to helpdir (%HELPDIR%), or assumes it as current directory, and
echo invokes nmk with [params]
echo.
echo [special flags] MUST PRECEDE [params], and are one or more of the
echo following:
echo.
echo   clean	  sets CLEAN=
echo   nodebug	  sets DEBUG=0
echo   debug	  sets DEBUG=1
echo   tools	  sets TOOLS=
echo   test	  sets TEST=
echo   c6	  sets C6=
echo   browse	  sets BROWSE=
echo   cover	  sets COVER=
echo   profile	  sets PROFILE=
echo.
echo NOTE: equal signs cannot be passed to nmk using this batch file. You
echo have to use the [special flags], above, or invoke nmk directly. (Thank
echo you DOS).
echo.
GOTO END
:NOTH

if NOT "%1" == "-o" GOTO NOTO

: -o file: redirect output to the named file
:
set REDIRFIL=%2
shift
shift
IF NOT %REDIRFIL% == "" GOTO argumentloop
echo error: no -o output file specified
GOTO END
:NOTO

: This is a hack that allows us to put all the work for both real and protect
: mode into one batch file. The protect mode versions invoke us with the
: optional parameter.
:
IF NOT "%1" == "protect" GOTO NOTPROTECT
set PROTECT=1
shift
GOTO argumentloop
:NOTPROTECT


: special cases to get around inability to pass equal signs on command line
:
IF "%1" == "clean"    echo CLEAN=   >>%TMP%\help31.tmp
IF "%1" == "nodebug"  echo DEBUG=0  >>%TMP%\help31.tmp
IF "%1" == "debug"    echo DEBUG=1  >>%TMP%\help31.tmp
IF "%1" == "test"     echo TEST=    >>%TMP%\help31.tmp
IF "%1" == "tools"    echo TOOLS=   >>%TMP%\help31.tmp
IF "%1" == "c6"       echo C6=1	    >>%TMP%\help31.tmp
IF "%1" == "browse"   echo BROWSE=1 >>%TMP%\help31.tmp
IF "%1" == "cover"    echo COVER=1  >>%TMP%\help31.tmp
IF "%1" == "profile"  echo PROFILE=1 >>%TMP%\help31.tmp

: This HACK appends the appropriate setting to the option file which will be
: included by the makefiles, thus setting the appropriate switch, or
: overriding the previous value.
:
: Note that this relies on COPY not copying an empty file. (i.e. .tm2 will
: not be created if .tmp is empty)
:
COPY %TMP%\help31.tmp %TMP%\help31.tm2 >%TMP%\hmake.tmp
IF NOT EXIST %TMP%\help31.tm2 GOTO NOTSPECIAL
type %TMP%\help31.tmp
type %TMP%\help31.tmp >>%INIT%\help31.opt
del %TMP%\help31.tmp
del %TMP%\help31.tm2
shift
GOTO argumentloop

:NOTSPECIAL
del %TMP%\help31.tmp


: The end of argument processing. Fall into real work
:
IF NOT "%REDIRFIL%" == "" GOTO REDIRECT
IF NOT "%PROTECT%" == "" GOTO PROTECT1
echo on
nmake %1 %2 %3 %4 %5 %6 %7 %8 %9
@echo off
GOTO END
:PROTECT1
echo on
NMAKE %1 %2 %3 %4 %5 %6 %7 %8 %9
@echo off
GOTO END

:REDIRECT
IF NOT "%PROTECT%" == "" GOTO PROTECT2
IF NOT "%THCTOOLS%" == "" GOTO TOOLSOK
echo error: To redirect, I need to know where the THCTOOLS are. Please
echo set THCTOOLS to the root directory of your enlistment in that project.
GOTO END

:TOOLSOK
echo Redirecting to %REDIRFIL%
echo on
%THCTOOLS%\binr\rdr %REDIRFIL% %THCTOOLS%\binr\nmake.exe %1 %2 %3 %4 %5 %6 %7 %8 %9
@echo off
GOTO END

:PROTECT2
echo on
NMAKE %1 %2 %3 %4 %5 %6 %7 %8 %9 >%REDIRFILE% 2>&1
@echo off

:END
del %TMP%\hmake.tmp
set REDIRFIL=
