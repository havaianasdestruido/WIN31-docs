@if "%1"=="retail" goto start_retail
@if "%1"=="debug" goto start_debug

cd \sonic\rbin
chmode -r *.*
echo y | del *.*

cd \sonic\rinc
chmode -r *.*
chmode +r mmsysver.h mmsysver.ver
echo y | del *.*

cd \sonic\rlib
chmode -r *.*
echo y | del *.*

cd \sonic\retail
chmode -r *.*
echo y | del *.*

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

@goto exit

:helpmsg
@echo BUILD [BUILD NUMBER]
@goto escape

:error
@echo *********  BUILD FAILED ************
goto escape

:exit
@echo Build completed
:escape
