@echo off
pushdir
c:

cd \dev\windows
newline
echo Ssyncing up to LZEXPAND.DLL and LZEXPAND.SYM...
ssync lzexpand.dll lzexpand.sym
echo Checking out LZEXPAND.DLL and LZEXPAND.SYM...
out lzexpand.dll lzexpand.sym
cd \proj\win31\core\lz\lzexpand
echo Copying new LZEXPAND.DLL and new LZEXPAND.SYM...
copy lzexpand.dll \dev\windows > nul
copy lzexpand.sym \dev\windows > nul
cd \dev\windows
echo Checking in LZEXPAND.DLL and LZEXPAND.SYM...
in -c "Latest debug build." lzexpand.dll lzexpand.sym

cd \dev\lib
newline
echo Ssyncing up to LZEXPAND.LIB...
ssync lzexpand.lib
echo Checking out LZEXPAND.LIB...
out lzexpand.lib
cd \proj\win31\core\lz\lzexpand
echo Copying new LZEXPAND.LIB...
copy lzexpand.lib \dev\lib > nul
cd \dev\lib
echo Checking in LZEXPAND.LIB...
in -c "Latest debug build." lzexpand.lib

cd \dev\lib
newline
echo Ssyncing up to DOS LZ libraries...
ssync lzexps.lib lzexpm.lib lzexpc.lib lzexpl.lib
echo Checking out DOS LZ libraries...
out lzexps.lib lzexpm.lib lzexpc.lib lzexpl.lib
cd \proj\win31\core\lz\lzexpand
echo Copying new DOS LZ libraries...
copy lzexps.lib \dev\lib > nul
copy lzexpm.lib \dev\lib > nul
copy lzexpc.lib \dev\lib > nul
copy lzexpl.lib \dev\lib > nul
cd \dev\lib
echo Checking in DOS LZ libraries...
in -c "Latest debug build." lzexps.lib lzexpm.lib lzexpc.lib lzexpl.lib

newline
echo Finished checking in new libraries.
newline
popdir
