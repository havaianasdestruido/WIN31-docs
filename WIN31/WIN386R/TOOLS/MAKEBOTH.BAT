C:
cd \win386
out -f Makeflag.Mk
IF ERRORLEVEL == 1 GOTO Fail
Echo Makeflag=-DPCAT -DRETAIL > Makeflag.Mk
nmake loader
IF ERRORLEVEL == 1 GOTO Fail
nmake win386
IF ERRORLEVEL == 1 GOTO Fail
tools\attch386
copy win386.exe .\retail
copy win386.sym .\retail
copy win386.map .\retail
in -i makeflag.mk
IF ERRORLEVEL == 1 GOTO Fail
nmake loader
IF ERRORLEVEL == 1 GOTO Fail
nmake win386
IF ERRORLEVEL == 1 GOTO Fail
tools\attch386
goto Worked

:Fail
del \win386\win386.exe
del \win386\win386.386

:Worked
