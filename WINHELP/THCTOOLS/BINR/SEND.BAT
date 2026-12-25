@echo off
:
: send.cmd
:
:    used to send files from the current directory to the equivalent directory
:    on the Mac connected through scsi.  it substitutes the HELPDIR root with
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
set type="TEXT"
set creator="MPS "
if "%1" == "-t" shift
goto :skip1
:resource
set flag=-r
set type="%2"
set creator="%3"
shift 3

:skip1

:
: set up a variable depending on if there are multiple files to send
:
if not "%2"=="" goto :skip2
for %%x in (%1) do if not %%x == %1 goto :skip2
set fname=:%1

:skip2

:
: and now send all the arguments through sc
:
sc copy -v %flag% -c %creator% -t %type% %1 %2 %3 %4 %5 %6 %7 %8 %9 ":%macdir%%fname%"

:
: clean up the environment
:
del %temp%\sendtmp1.cmd
del %temp%\sendtmp2.cmd
set type=
set flag=
set creator=
set helpdir1=
set macdir=
set fname=
