@echo on

@rem SONIC Project Build Batch file
@rem
@rem    Debug ##          -- do a normal "make" in all listed directories
@rem    Clean             -- empty the local "bin", "inc", and "lib" director-
@rem                         ies then do a clean in each directory
@rem    Retail   ##       -- do a "make" DEBUG=NO in each directory
@rem    SDK               -- do a retail debug build  DEBUG=RETAIL
@rem
@rem    note that in order to guarantee a clean build, the RBIN, RLIB and
@rem    RINC directories must not be in the PATH, LIB and INC environment
@rem    variables respectivly. Unfortunately DOS is too stupid to let me
@rem    do this environment change from inside a batch file.

@rem check input parameters.

if "%1"=="" goto helpmsg
if "%2"=="" goto main
if "%2"<>"strict" goto helpmsg

:main

if "%1"=="debug" goto build
if "%1"=="clean" goto clean
if "%1"=="retail" goto build
if "%1"=="sdk" goto build

@goto helpmsg

:clean

@rem
@rem if "%1"==CLEAN then first clean directories
@rem DOONE.BAT handles clean
@rem 

echo y | del d:\sonic\bin\*.*
echo y | del d:\sonic\inc\*.*
echo y | del d:\sonic\lib\*.*

@goto process

:build

if "%1"=="debug"   set DEBUG=
if "%1"=="retail"  set DEBUG=NO
if "%1"=="sdk"     set DEBUG=RETAIL

copy d:\sonic\rinc\mmsysver.h    d:\sonic\inc > nul
copy d:\sonic\rinc\mmsysver.ver  d:\sonic\inc > nul

:process

call d:\sonic\build\doone   %1  mmsystem %2
if errorlevel 1 goto error

@rem VxDs

@rem VSBD is dependent on VADLIBD

call d:\sonic\build\doone   %1  timer\vtdapi %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  vadlibd %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  vsbd %2
if errorlevel 1 goto error

@rem Drivers

call d:\sonic\build\doone   %1  mmsound %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  timer %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  adlib %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  sndblst1 %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  sndblst2 %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  speaker %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  mpu401 %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  mciwave %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  mciseq %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  mcicda %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  mcipionr %2
if errorlevel 1 goto error

@rem CPL applets

call d:\sonic\build\doone   %1  cpl\drivers %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  cpl\midi %2
if errorlevel 1 goto error
call d:\sonic\build\doone   %1  cpl\sound %2
if errorlevel 1 goto error

@rem Accessories

call d:\sonic\build\doone   %1  soundrec %2
if errorlevel 1 goto error
command.com /E:10240 /C d:\sonic\build\doone %1  mplayer %2
if errorlevel 1 goto error
@rem call d:\sonic\build\doone   %1  soundrec\font %2

@goto exit

:helpmsg
@echo DOITALL  [debug/clean/retail/sdk] [strict]
@echo     *
@echo     Build         -- Do a normal "make" in all listed directories
@echo     Clean         -- Empty the local "bin", "inc", and "lib" directories
@echo                      then do nmake clean in each directory
@echo     Retail        -- Do a "make" DEBUG=NO in each directory
@echo     SDK           -- Do a "make" DEBUG=RETAIL in each directory
@echo     *
@echo     strict        -- Optional strict type compilation
@echo     *
@echo     Note that in order to guarantee a clean build, the RBIN, RLIB and
@echo     RINC directories must not be in the PATH, LIB and INC environment
@echo     variables respectivly. Unfortunately DOS is too stupid to let me
@echo     do this environment change from inside a batch file.
@goto escape

:error 
@echo *********  DOITALL %1 %2 FAILED ************
goto escape

:exit
@echo DOITALL Complete!
:escape
