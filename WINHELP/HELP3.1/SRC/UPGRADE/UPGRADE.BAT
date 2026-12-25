
:   This batch file will upgrade all help 2.5 files to help 3.0 files.
: It must be run in the root of the directory structure containing
: the files to be updated.  The directory containing this file
: (and its associated utilites) must be on the current path.

:    The first argument to this batch file, if any, becomes the name
: of the output file.  Default is help.hpj.

: hfile -- name of project file to be updated.
: ofile -- name of output file.

if "%TMP%" == "" goto ErrNoTmp

: Check for all utilities used by this batch file:
if "%2" == "/q" goto BypassCheck
echo Checking utilites...
where /q grep.exe
if Errorlevel==1 goto ErrNoUtil
where /q mkmap.exe
if Errorlevel==1 goto ErrNoUtil
where /q xsort.exe
if Errorlevel==1 goto ErrNoUtil
where /q uniq.exe
if Errorlevel==1 goto ErrNoUtil
where /q flist.exe
if Errorlevel==1 goto ErrNoUtil
where /q fixup.exe
if Errorlevel==1 goto ErrNoUtil
where /q awk.exe
if Errorlevel==1 goto ErrNoUtil
where /q batman.exe
if Errorlevel==1 goto ErrNoUtil
where /q cat.exe
if Errorlevel==1 goto ErrNoUtil
where /q rm.exe
if Errorlevel==1 goto ErrNoUtil
:BypassCheck


set T=######  Temporary space for batman program ########

: Set input file name.
set hfile=mpidfnam.hlp
if EXIST %hfile% goto DoUpgrade
set hfile=mpidfnam.txt
if NOT EXIST %hfile% goto ErrNoFile

:DoUpgrade

: Set output file name.
set ofile=help.hpj
if NOT "%1" == "" set ofile=%1

: Split input file into a context id map (map.tmp) and 
: a list of files (file1.tmp).
grep -v RANGE %hfile% | mkmap %TMP%\map.tmp %TMP%\file1.tmp

: Remove duplicate filenames
xsort %TMP%\file1.tmp | uniq > %TMP%\file2.tmp

: Determine location of files
flist < %TMP%\file2.tmp > %TMP%\files.tmp

: Upgrade all files.
fixup < %TMP%\files.tmp


: Write output file.
echo [ALIAS]                    > %ofile%
echo {printf $1 "=" $1 "!1\n"}  > %TMP%\awk.tmp
awk -f %TMP%\awk.tmp %TMP%\files.tmp >> %ofile%
batman NEWLINE                  >> %ofile%

echo [MAP]                      >> %ofile%
cat %TMP%\map.tmp               >> %ofile%
batman NEWLINE                  >> %ofile%

echo [FILES]                    >> %ofile%
cat %TMP%\files.tmp             >> %ofile%


: Clean up old files.
rm %TMP%\*.tmp
:rm %hfile%
goto exit



:ErrNoTmp
echo error:  Must set temporary directory (TMP environment variable).
goto exit

:ErrNoFile
echo error:  Could not find mpidfnam.hlp.
goto exit

:ErrNoUtil
echo error:  Some utilities are missing from your path.
goto exit

:exit
set hfile=
set ofile=
set T=
