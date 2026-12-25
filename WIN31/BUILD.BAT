REM Windows 3.1 build batch file.

        call setenv

        echo Make sure you ssync in \win31 on both PRIDRIVE and SECDRIVE.
        pause


if "%1"=="BUILDALL" goto SSYNC
if "%1"=="BUILDONE" goto SSYNC
if "%1"=="BUILDTWO" goto SSYNC
@echo off
echo ************************************************************************
echo * USAGE: build [buildparameter]                                        *
echo * build parameters:                                                    *
echo *     BUILDALL - Build all projects.                                   *
echo *     BUILDONE - Build apps, core, and external projects               *
echo *     BUILDTWO - Build drivers, help, sdk, win386r and win386d projects*
echo ************************************************************************
@echo on
goto EGRESS


REM Connect drives for SLM.
:SSYNC


REM First, ssync up to all projects in question:

           cd \win31
           c:\bin\tools\clean /q
rem        call bldssync apps
rem        call bldssync build
rem        call bldssync core
rem        call bldssync dev
rem        call bldssync help
rem
rem        %SECDRIVE%
rem        cd \win31
rem        c:\bin\tools\clean /q
rem        call bldssync drivers
rem        call bldssync sdk
rem        call bldssync sdk\samples\samples
rem        call bldssync sdk\samples\guide
rem        call bldssync win386d
rem        call bldssync win386r
rem        call bldssync win386r\pifedit
rem        call bldssync win386r\winmem32
rem        call bldssync win386r\w386cpl
rem        cd \win31
rem
rem        %PRIDRIVE%


if "%1"=="BUILDALL" goto BUILDTOOLS
if "%1"=="BUILDONE" goto BUILDTOOLS
goto BUILDSEC

REM Build the prelim core project first:
REM The tools are only build by the primary build machine, if two build
REM machines are working in parallel.

:BUILDTOOLS

time < c:\bin\batch\cr.txt               >> %PRIDRIVE%\win31\logs\logfile.txt
        set drive=%PRIDRIVE%
        set project=core
        set app=inc
        goto BUILDIT
:inc

        set app=libw
        goto BUILDIT
:libw

        set drive=%PRIDRIVE%
        set project=core
        set app=lz
        goto BUILDIT
:lz

        set drive=%SECDRIVE%
        set project=sdk
        set app=ole
        goto BUILDIT
:ole

        set app=ddeml
        goto BUILDIT
:ddeml
        
        set app=commdlg
        goto BUILDIT
:commdlg

        set app=ver
        goto BUILDIT
:ver

        set drive=%PRIDRIVE%
        set project=core
        set app=toolhelp
        goto BUILDIT
:toolhelp

        cd \win31\dev
        in -ofvrc ""
        type %PRIDRIVE%\win31\logs\logfile.txt
rem         pause

REM #########################################################################

time < c:\bin\batch\cr.txt               >> %PRIDRIVE%\win31\logs\logfile.txt
REM Build the apps project first:
REM From this section down to the label BUILDSEC is build by the primary
REM build machine if two build machines are working in parallel.

        set drive=%PRIDRIVE%
        set project=apps
        set app=common
        goto BUILDIT
:common

        set app=calc
        goto BUILDIT
:calc

        set app=calendar
        goto BUILDIT
:calendar

        set app=cardfile
        goto BUILDIT
:cardfile

        set app=clipbrd
        goto BUILDIT
:clipbrd

        set app=clock
        goto BUILDIT
:clock

        set app=notepad
        goto BUILDIT
:notepad

        set app=packager
        goto BUILDIT
:packager

        set app=pbrush
        goto BUILDIT
:pbrush

        set app=readme
        goto BUILDIT
:readme

        set app=wallpape
        goto BUILDIT
:wallpape

        set app=recorder
        goto BUILDIT
:recorder

        set app=setup
        goto BUILDIT
:setup

        set app=sysedit
        goto BUILDIT
:sysedit

        set app=charmap
        goto BUILDIT
:charmap

        set app=terminal
        goto BUILDIT
:terminal

        set app=tutor
        goto BUILDIT
:tutor

        set app=write
        goto BUILDIT
:write

        set app=games
        goto BUILDIT
:games


REM #########################################################################
REM Build the core project next:
time < c:\bin\batch\cr.txt               >> %PRIDRIVE%\win31\logs\logfile.txt
        
        set drive=%PRIDRIVE%
        set project=core
        set app=dosx
        goto BUILDIT
:dosx

        set app=fonts
        goto BUILDIT
:fonts

        set app=gdi
        goto BUILDIT
:gdi

        set app=kernel
        goto BUILDIT
:kernel

        set app=language
        goto BUILDIT
:language

        set app=shell
        goto BUILDIT
:shell

        set app=system
        goto BUILDIT
:system

        set app=user
        goto BUILDIT
:user

        set app=winoldap
        goto BUILDIT
:winoldap

        set app=grabbers
        goto BUILDIT
:grabbers

REM #########################################################################
REM Build the sdk project next:
time < c:\bin\batch\cr.txt               >> %PRIDRIVE%\win31\logs\logfile.txt

        set drive=%SECDRIVE%
        set project=sdk
        set app=msd
        goto BUILDIT
:msd

        set app=sherlock
        goto BUILDIT
:sherlock


REM #########################################################################

if "%1"=="BUILDALL" goto BUILDSEC
goto EGRESS


REM #########################################################################

REM Build the drivers project next:
REM From here on the projects are built by the secondary build machine if
REM two build machines are working in parallel.

:BUILDSEC
if "%1"=="BUILDALL" goto NORESYNC

REM Wait until primary build machine has built tools, libs and includes.
        
        pause
        cd \win31\dev
        call bldssync
        cd \win31

rem Build Private Version of VERSION.H
rem         cd \win31\core\inc
rem         ssync version.h
rem         echo #define OFFICIAL   1 > temp.h
rem         echo #define FINAL      1 >>temp.h
rem         type version.h            >>temp.h
rem         call o version.h
rem         copy temp.h version.h
rem         call i version.h
rem         cd \win31

REM Ressync to get tools, includes and libs built by the primary build machine.
REM Skip this if one machine is performing entire build.


:NORESYNC

REM #########################################################################
time < c:\bin\batch\cr.txt               >> %PRIDRIVE%\win31\logs\logfile.txt

        set drive=%SECDRIVE%
        set project=drivers
        set app=printers
        goto BUILDIT
:printers

        set app=display
        goto BUILDIT
:display

        set app=dos
        goto BUILDIT
:dos

        set app=keyboard
        goto BUILDIT
:keyboard

        set app=network
        goto BUILDIT
:network

        set app=mouse
        goto BUILDIT
:mouse

        set app=comm
        goto BUILDIT
:comm

        set app=power
        goto BUILDIT
:power

        set app=3rdparty
        goto BUILDIT
:3rdparty

REM #########################################################################
REM Build the pifedit, wdeb386, and winmem32 sub-projects:
time < c:\bin\batch\cr.txt               >> %PRIDRIVE%\win31\logs\logfile.txt

REM Build the pifedit, wdeb386, and winmem32 sub-projects:

        set drive=%SECDRIVE%
        set project=.
        set app=pifedit
        goto BUILDIT
:pifedit

        set app=cpwin386
        goto BUILDIT
:cpwin386

        set app=winmem32
        goto BUILDIT
:winmem32

REM Build the RETAIL win386 project:
time < c:\bin\batch\cr.txt               >> %PRIDRIVE%\win31\logs\logfile.txt

        set app=win386r
        goto BUILDIT
:win386r

REM Build the DEBUG win386 project:
time < c:\bin\batch\cr.txt               >> %PRIDRIVE%\win31\logs\logfile.txt

        set app=win386d
        goto BUILDIT
:win386d        


REM #########################################################################
REM Build the help project
time < c:\bin\batch\cr.txt               >> %PRIDRIVE%\win31\logs\logfile.txt

        set drive=%PRIDRIVE%
        set project=help
        set app=help
        goto BUILDIT
:help

goto EGRESS

REM #########################################################################

:BUILDIT
        %drive%
        cd \win31\%project%
        echo BUILDING %app%             >> %PRIDRIVE%\win31\logs\logfile.txt
        tee xmsmake MIGRATE=1 PROJDRIVE=%drive% %app%     >> %PRIDRIVE%\win31\logs\%app%.txt
        if ERRORLEVEL 1 goto ERROR
        del %PRIDRIVE%\win31\logs\%app%.txt
        %PRIDRIVE%        
        goto OK
:ERROR
        %PRIDRIVE%
rem        copy %PRIDRIVE%\win31\logs\%app%.txt i:\rickem\build
        echo ERROR                      >> %PRIDRIVE%\win31\logs\logfile.txt
:OK
        type %PRIDRIVE%\win31\logs\logfile.txt
rem         copy %PRIDRIVE%\win31\logs\logfile.txt i:\rickem\build\%1.txt
        goto %app%




:EGRESS
%PRIDRIVE%
cd \win31
set project=
set apps=
time < c:\bin\batch\cr.txt              >> %PRIDRIVE%\win31\logs\logfile.txt
