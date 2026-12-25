@echo off
echo This is the "make file" which makes a realease disk for the LoadHi VxD.
echo ÿ
echo     USAGE: makerel x:
echo where x: is the floppy drive you want the release disk built on.
echo ÿ
echo ASSUMES: Current drive/directory is the directory where makerel.bat is.
echo          \WIN386\TOOLS directory contains the WIN386 3.00 tools.
echo          \WIN386\INCLUDE directory contains the WIN386 3.00 VMM.INC.
echo          Correct DOS format command (DOS 5.00 assumed) is on the path.
echo ÿ
echo ^C to stop, anything else to continue
pause
if %1foo==foo goto usage
echo Insert Disk to make realese on in %1, type a key when ready
pause
format %1 /u
label %1 LOADHI  310
md %1\STUB
md %1\SRC
md %1\INCLUDE
md %1\RETOBJ
md %1\DBGOBJ
md %1\TOOLS
copy LOADHIXD.LNK               %1\LOADHID.LNK
copy LOADHIXR.LNK               %1\LOADHIR.LNK
copy MAKEVXDD.BAT               %1\
copy MAKEVXDR.BAT               %1\
copy README.TXT                 %1\
copy STUB\MAKESTUB.BAT          %1\STUB
copy STUB\INT2FAPI.INC          %1\STUB
copy STUB\LHITST.ASM            %1\STUB
copy \win386\tools\MASM5.EXE    %1\TOOLS
copy \win386\tools\LINK5.EXE    %1\TOOLS
copy \win386\tools\LINK386.EXE  %1\TOOLS
copy \win386\tools\ADDHDR.EXE   %1\TOOLS
copy \win386\include\VMM.INC    %1\INCLUDE
copy umb.asm                    %1\SRC
copy copyinst.asm               %1\SRC
copy LOADHIT.DEF                %1\SRC\LOADHI.DEF
copy MAKEUMB.BAT                %1\SRC
@echo on
\win386\tools\masm5 -w2  -Mx -t -DRETAIL -I\win386\include -p .\LOADHI.asm;
\win386\tools\masm5 -w2  -Mx -t -DRETAIL -I\win386\include -p .\INSTSWAP.asm;
\win386\tools\masm5 -w2  -Mx -t -DRETAIL -I\win386\include -p .\INSTINIT.asm;
@echo off
copy LOADHI.OBJ                 %1\RETOBJ
copy INSTINIT.OBJ               %1\RETOBJ
copy INSTSWAP.OBJ               %1\RETOBJ
@echo on
\win386\tools\masm5 -w2  -Mx -t -DDEBUG -I\win386\include -p .\LOADHI.asm;
\win386\tools\masm5 -w2  -Mx -t -DDEBUG -I\win386\include -p .\INSTSWAP.asm;
\win386\tools\masm5 -w2  -Mx -t -DDEBUG -I\win386\include -p .\INSTINIT.asm;
@echo off
copy LOADHI.OBJ                 %1\DBGOBJ
copy INSTINIT.OBJ               %1\DBGOBJ
copy INSTSWAP.OBJ               %1\DBGOBJ
del  LOADHI.OBJ
del  INSTINIT.OBJ
del  INSTSWAP.OBJ
goto done

:usage
echo USAGE: makerel x:
:done
echo ÿ
