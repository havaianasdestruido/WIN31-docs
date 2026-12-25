cd ..
REM batch file to build VMDOSAPP

cd vmdosapp\grabber
..\..\tools\nmk
IF ERRORLEVEL 1 goto exit
copy ega.gr3 ..\..
copy ega.sym ..\..
copy vga.gr3 ..\..
copy vga.sym ..\..
copy vgamono.gr3 ..\..
copy vgamono.sym ..\..
copy 8514.gr3 ..\..
copy 8514.sym ..\..
copy v7vga.gr3 ..\..
copy v7vga.sym ..\..
copy cga.gr3 ..\..
copy cga.sym ..\..
copy plasma.gr3 ..\..
copy plasma.sym ..\..
copy herc.gr3 ..\..
copy herc.sym ..\..
cd ..\..

rem cd vmdosapp\grabber\v7vga
rem if NOT EXIST v7grb goto EndVideo7
rem ..\..\..\tools\make v7grb
rem copy v7vga.gr3 ..\..\..
rem copy v7vga.sym ..\..\..\v7vgagr3.sym
rem :EndVideo7
rem cd ..\..\..

cd vmdosapp
..\tools\nmk
IF ERRORLEVEL 1 goto exit
copy winoa386.mod ..
copy winoa386.sym ..
cd ..

cd vmdosapp\fonts
..\..\tools\nmk
IF ERRORLEVEL 1 goto exit
copy *.fon ..\..
cd ..\..
