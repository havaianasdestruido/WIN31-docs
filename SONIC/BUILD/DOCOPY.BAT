if "%1"=="debug" goto debug
if "%1"=="retail" goto retail
if "%1"=="sdk" goto sdk

goto exit

:debug
cd c:\sonic\rbin
copy ..\bin\*.*
cd c:\sonic\rlib
copy ..\lib\*.*
cd c:\sonic\rinc
del ..\inc\mmsysver.h
del ..\inc\mmsysver.ver
copy ..\inc\*.*

goto exit

:retail
cd c:\sonic\retail
copy ..\bin\*.*

goto exit

:sdk

cd c:\sonic\sdk\debug
copy c:\sonic\bin\mmsystem.dll
copy c:\sonic\bin\mmsystem.sym

cd c:\sonic\sdk\nodebug
copy c:\sonic\retail\mmsystem.dll
copy c:\sonic\retail\mmsystem.sym

cd c:\sonic\sdk\inc
mkpublic \sonic\inc\mmsystem.h \sonic\sdk\inc\mmsystem.h
mkpublic \sonic\inc\mmsystem.inc \sonic\sdk\inc\mmsystem.inc

cd c:\sonic\sdk\wlib
copy c:\sonic\lib\mmsystem.lib

cd c:\sonic\sdk\dll
copy c:\sonic\retail\mcipionr.drv

cd c:\sonic\sdk\restools
copy c:\sonic\bin\markmidi.exe

cd c:\sonic\ddk
mkpublic \sonic\inc\mmddk.h \sonic\ddk\mmddk.h
mkpublic \sonic\inc\mmddk.inc \sonic\ddk\mmddk.inc


:exit

cd \sonic\build
