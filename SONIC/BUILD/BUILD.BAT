if "%1"=="" goto helpmsg
if "%2"=="" goto helpmsg
if "%3"=="retail" goto start_retail
if "%3"=="debug" goto start_debug
if "%3"=="sdk" goto start_sdk
if "%3"=="release" goto start_release

cd \sonic
ssync -vr
cd \sonic
call \sonic\ssyncdrv.bat

echo on

cd \sonic\rbin
out *.*
echo y | del *.*

cd \sonic\rinc
out *.*
in -i mmsysver.h mmsysver.ver
echo y | del *.*

cd \sonic\rlib
out *.*
echo y | del *.*

cd \sonic\retail
out *.*
echo y | del *.*

cd \sonic\sdk\debug
out *.*
echo y | del *.*

cd \sonic\sdk\nodebug
out *.*
echo y | del *.*

cd \sonic\sdk\inc
out *.*
echo y | del *.*

cd \sonic\sdk\dll
out *.*
in -i oemsetup.inf
echo y | del *.*

cd \sonic\sdk\wlib
out *.*
echo y | del *.*

cd \sonic\sdk\restools
out *.*
echo y | del *.*


cd \sonic\ddk
out mmddk.inc
out mmddk.h
del mmddk.inc
del mmddk.h

cd \sonic\rinc
out mmsysver.h
sed s/%1/%2/ < mmsysver.h > mmsysver.h
in -c "%2" mmsysver.h

cd \sonic\build
call \sonic\build\doitall.bat clean
if errorlevel 1 goto error
; if retail breaks, start here again

:start_retail

call \sonic\build\doitall.bat retail
if errorlevel 1 goto error
call \sonic\build\docopy.bat retail
call \sonic\build\doitall.bat clean
if errorlevel 1 goto error

rem if debug breaks, start here again

:start_debug
call \sonic\build\doitall.bat debug
if errorlevel 1 goto error
call \sonic\build\docopy.bat debug
call \sonic\build\doitall.bat clean
if errorlevel 1 goto error

rem if sdk breaks, start here

:start_sdk
copy \sonic\rinc\mmsysver.h \sonic\inc\mmsysver.h
copy \sonic\rinc\mmsysver.ver \sonic\inc\mmsysver.ver
call \sonic\build\doone.bat sdk mmsystem
call \sonic\build\doone.bat retail markmidi
if errorlevel 1 goto error
call \sonic\build\docopy.bat sdk

rem if release breaks, start here

:start_release
cd \sonic
in -vroc "build %2"
net use m: \\mmsx\elmer fudd
mv m:\sonic m:\sonic%1
call \sonic\build\dorel.bat m:\sonic

@goto exit

:helpmsg
@echo BUILD <BUILD NUMBER>
@goto escape

:error
@echo *********  BUILD %1 %2 FAILED ************
goto escape

:exit
@echo Build completed
:escape


