@rem   error checking.

if "%1" == "" goto helpmsg
if "%2" == "" goto helpmsg

if "%2" == "debug" goto helpmsg
if "%2" == "clean" goto helpmsg
if "%2" == "retail" goto helpmsg
if "%2" == "sdk" goto helpmsg
if "%2" == "help" goto helpmsg

set STRICT=
if "%3" == "" goto nostrict
if "%3" <> "strict" goto helpmsg
set STRICT=STRICT=YES

:nostrict

set MD=%2

:sonic

set DIR=sonic
cd \sonic\%MD%
@goto continue

:continue
if "%1" == "debug" goto debug
if "%1" == "sdk" goto sdk
if "%1" == "clean" goto clean
if "%1" == "retail" goto retail

@goto helpmsg

:clean

@echo ========================== clean %MD% =======================
if not exist \%DIR%\%MD%\makefile. goto error
@rem makesure all makefiles have clean
@rem or makesure root makefile cleans sub dirs.
walkslm xmake clean
if "%1"=="cleanssync" goto ssync
@goto exit

:debug
@echo ========================== building %MD% =======================
if not exist \%DIR%\%MD%\makefile goto error
xmake %STRICT%
if errorlevel 1 goto error
@goto exit


:retail
@echo ========================== retail %MD% =======================
if not exist \%DIR%\%MD%\makefile goto error
xmake DEBUG=NO %STRICT%
if errorlevel 1 goto error
@goto exit

:sdk
@echo ========================== retail %MD% =======================
if not exist \%DIR%\%MD%\makefile goto error
xmake DEBUG=RETAIL %STRICT%
if errorlevel 1 goto error
@goto exit

:helpmsg
@echo DOONE  [action] [project dir] [strict]
@echo        [action = clean/ssync/debug/retail/cleanssync]
@echo        [strict = optional strict compilation]
@echo        *
@echo        changes directory to project dir and performs the action:
@echo        clean = xmake clean
@echo        ssync = ssync -rv
@echo        debug = xmake
@echo        retail = xmake DEBUG=NO
@echo        cleanssync = clean, then ssync.
@goto escape

:ssyncbuild
@echo ========================== ssync & build %MD% ================
if not exist \%DIR%\%MD%\makefile. goto error
ssync -vr
xmake %STRICT%
@goto exit

:help
@echo ========================== help %MD% =======================
if not exist \%DIR%\%MD%\makefile goto error
xmake MAKE=xmake help
if errorlevel 1 goto error
@goto exit

:extract
@echo ========================== extract %MD% =======================
if "%3"=="" goto exit
extract -o \ext\%3.ext *.c *.d *.asm
if errorlevel 1 goto error
@goto exit

:cleanall
cd \%DIR%
for %%d in (*.*) do call clean %%d
@goto exit

:error

@echo *********  ERROR %1 %MD% ************
@echo ********* ERROR %1 %MD% ************ >> c:\sonic\build\errors.log
@goto exit

:exit
cd \%DIR%\BUILD
:escape
