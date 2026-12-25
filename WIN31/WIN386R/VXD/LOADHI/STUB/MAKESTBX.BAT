..\tools\masm5 -I. %1 lhitst;
IF ERRORLEVEL == 1 GOTO ERROR
..\tools\link lhitst;
IF NOT ERRORLEVEL == 1 GOTO END
:ERROR
@echo off
ECHO ERROR BUILDING FASTDISK STUB
Del LHITST.EXE
@echo on
GOTO Quit
:END
Copy LHITST.EXE ..
:Quit
