@echo off
:
: take.cmd
:
:    used to get files from the Mac in the equivalent directory to the one
:    the shell is currently in.  it substitutes the HELPDIR root with
:    the MACHELPDIR root and then assumes a matching tree from there.
:
:  arguments:
:    -r to signal that the files should be created as resource forks. this flag
:       must be followed by the type and creator values.
:    -t (or blank) to specify text (data fork) files
:
:    a file list (up to 9 entries) which can include wildcards
: -----
:
: first create the mac directory name
:
echo set helpdir1=> %temp%\sendtmp1.cmd
echo %helpdir% | sed -e "s/\\/\\\\/" -e "y/abcdefghijklmnopqrstuvwxyz/ABCDEFGHIJKLMNOPQRSTUVWXYZ/" >> %temp%\sendtmp1.cmd
sed -e "N" -e "s/\n//g" -e "s/[ \t\n]*$//" < %temp%\sendtmp1.cmd > %temp%\sendtmp2.cmd
call %temp%\sendtmp2.cmd
echo set macdir=> %temp%\sendtmp1.cmd
cd | sed -e "s/%helpdir1%/%machelpdir%/" -e "s/\\/:/g" -e "s/ //g" >> %temp%\sendtmp1.cmd
sed -e "N" -e "s/\n//g" -e "s/[ \t\n]*$//" < %temp%\sendtmp1.cmd > %temp%\sendtmp2.cmd
call %temp%\sendtmp2.cmd

:
: deal with the flags if there are any
:
if "%1" == "-r" goto :resource
set flag=-l
if "%1" == "-t" shift
goto :skip
:resource
set flag=-r
shift
:
: and now send all the arguments through sc
:

:skip

:
: and now send all the arguments through sc
:
sc copy -v %flag% "%macdir%:%1" %1

:
: clean up the environment
:
del %temp%\sendtmp1.cmd
del %temp%\sendtmp2.cmd
set flag=
set helpdir1=
set macdir=
