if "%1"==""         goto mkpm
if "%1"=="pm"       goto mkpm
if "%1"=="rm"       goto mkrm
if "%1"=="all"      goto mkpm

echo Usage: mk          - Make Protected Mode Winoldap (WINOA286)
echo        mk pm	- Make Protected Mode Winoldap (WINOA286)
echo        mk rm	- Make Real Mode Winoldap (WINOLDAP)
echo        mk all      - Make Protected And Real Mode Versions
goto errend

rem ##
rem ## Make Protected Mode Winoldap
rem ##
:mkpm
cd woa286pm
nmk -f winoldap
cd ..
if NOT "%1"=="all" goto end

rem ##
rem ## Make Real Mode Winoldap
rem ##
:mkrm
cd woa286rm
nmk -f winoldap
cd ..

:end
:errend
