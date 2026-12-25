cd >%tmp%\current.dir
cd %1
ssync -a
IF ERRORLEVEL 1 GOTO ERROR
IF ERRORLEVEL 0 GOTO OK

:ERROR
ECHO %1 SSYNC error >> d:\win31\logs\logfile.txt

:OK
type %tmp%\current.dir | do cd {}
