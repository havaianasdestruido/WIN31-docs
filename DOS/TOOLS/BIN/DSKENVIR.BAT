@echo off

rem SYNTAX: romenvir [drive:]
rem where "drive" is the letter of the drive with the dos50oak tree

rem  This batch file sets up the environment for building ROM DOS loads.
rem  Note that running this more than once per session will result in
rem  compounded growth of the path and probably related errors.

if "%1"=="" set oakdrive=C:
if not "%1"=="" set oakdrive=%1

set PATH=%oakdrive%\dos50oak\TOOLS\BIN;%PATH%

rem  If you have a RAM drive, it will probably speed up your system to
rem  point these variables to a temporary directory there.
set TEMP=%oakdrive%\dos50oak\tools\tmp
set TMP=%oakdrive%\dos50oak\tools\tmp

set INIT=%oakdrive%\dos50oak\tools\bin
set INCLUDE=%oakdrive%\dos50oak\tools\include
set LIB=%oakdrive%\dos50oak\tools\lib
set PROJ=500
set COUNTRY=usa-ms
set ROMDOS=
set BUILDER=YES
set TDSTAMP=/DATE:1991.11.11 /TIME:05.00.02
set DSK=360DSK0

rem  Clean up garbage which may remain from previous NMK use.
if exist %TMP%\pwb.shl del %TMP%\pwb.shl

rem  Remove any DEBUG environment variable definition ; M001
set DEBUG=

set oakdrive=
