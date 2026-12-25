rem check that FSDRIVE is set
if "%FSDRIVE%" == "" goto ERR_INSTRUCT

rem kill old use, then add \\FLIPPER\SCRATCH
net use %FSDRIVE% /D
net use %FSDRIVE% \\FLIPPER\SCRATCH

rem copy files from setup to flipper
copy APPS.INF   %FSDRIVE%\RELEASE\CURRENT
copy WBWIN.SRC  %FSDRIVE%\RELEASE\CURRENT
copy WBSYS.SRC %FSDRIVE%\RELEASE\CURRENT
copy WBRETAIL\SETUP.EXE %FSDRIVE%\RELEASE\CURRENT

goto END

:ERR_INSTRUCT
@echo FSDRIVE must be set

:END
