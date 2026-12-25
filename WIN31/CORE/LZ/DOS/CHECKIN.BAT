@echo off
pushdir
c:

cd \dev\tools
newline
echo Ssyncing up to COMPRESS.EXE and EXPAND.EXE...
ssync compress.exe expand.exe
echo Checking out COMPRESS.EXE and EXPAND.EXE...
out compress.exe expand.exe
cd \proj\win31\core\lz\dos
echo Copying new COMPRESS.EXE and new EXPAND.EXE...
copy compress.exe \dev\tools > nul
copy expand.exe \dev\tools > nul
cd \dev\tools
echo Checking in COMPRESS.EXE and EXPAND.EXE...
in -c "Latest debug build." compress.exe expand.exe

newline
echo Finished checking in new executables.
newline
popdir
