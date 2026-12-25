if "%1"==""         goto debug
if "%1"=="debug"    goto debug
if "%1"=="retail"   goto retail
if "%1"=="all"      goto debug
if "%1"=="drom"      goto drom
if "%1"=="rrom"      goto rrom

echo Usage: mk          - Make debug version
echo        mk debug    - Make debug version
echo        mk retail   - Make retail version
echo	    mk drom	- Make ROM Windows debug version
echo	    mk rrom	- Make ROM Windows retail version
echo        mk all      - Make debug, retail & profile versions
goto errend

rem ##
rem ## Make ROM Version (debug)
rem ##
:drom
xmsmake /i BREAK= MAP=map/li/warnfixup ROM=1 %2 %3 %4
goto end

rem ##
rem ## Make ROM Version (retail)
rem ##
:rrom
xmsmake /i RETAIL=1 BREAK= MAP=map/li/warnfixup ROM=1 %2 %3 %4
goto end

rem ##
rem ## Make debug Version
rem ##
:debug
xmsmake /i BREAK= MAP=map/li/warnfixup %2 %3 %4
if NOT "%1"=="all" goto end

rem ##
rem ## Make retail version
rem ##
:retail

xmsmake /i RETAIL=1 BREAK= MAP=map/li/warnfixup %2 %3 %4
if NOT "%1"=="all" goto end

:end
:errend
